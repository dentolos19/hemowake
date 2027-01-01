// The tray icon is a StatusNotifierItem and its menu a com.canonical.dbusmenu, both over D-Bus.
#define _GNU_SOURCE
#include "hemowake.h"
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Asks Blood to link libdbus, which package.blood lists as optional.
static const char dbus_library[] __attribute__((used, section(".blood.deplibs"), aligned(1))) = "dbus-1";

#define APP_NAME "me.dennise.hemowake"
#define WATCHER "org.kde.StatusNotifierWatcher"
#define ITEM "org.kde.StatusNotifierItem"
#define ITEM_PATH "/StatusNotifierItem"
#define MENU "com.canonical.dbusmenu"
#define MENU_PATH "/Menu"
#define PROPERTIES "org.freedesktop.DBus.Properties"
#define ICON_SIZE 32
#define MAX_LINES 32

static DBusConnection *bus;
static int32_t news = NOTHING;
static bool is_shown;
static bool is_awake;
static char menu_text[1024];
static dbus_uint32_t revision = 1;
// The id of an item is its line plus one, because 0 is the menu itself.
static struct { bool is_nested; char mark; char label[64]; } lines[MAX_LINES];
static int line_count;

DBusConnection *hemowake_tray_bus(void) {
    return bus;
}

static void send_message(DBusMessage *message) {
    dbus_connection_send(bus, message, NULL);
    dbus_message_unref(message);
}

static void add_to_tray(void) {
    const char *name = dbus_bus_get_unique_name(bus);
    DBusMessage *call = dbus_message_new_method_call(WATCHER, "/StatusNotifierWatcher", WATCHER, "RegisterStatusNotifierItem");
    dbus_message_append_args(call, DBUS_TYPE_STRING, &name, DBUS_TYPE_INVALID);
    dbus_message_set_no_reply(call, TRUE);
    send_message(call);
}

int32_t hemowake_tray_open(void) {
    bus = dbus_bus_get_private(DBUS_BUS_SESSION, NULL);
    if (!bus) return -1;
    dbus_connection_set_exit_on_disconnect(bus, FALSE);
    if (dbus_bus_request_name(bus, APP_NAME, DBUS_NAME_FLAG_DO_NOT_QUEUE, NULL) != DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER) {
        DBusMessage *call = dbus_message_new_method_call(APP_NAME, ITEM_PATH, APP_NAME, "Open");
        dbus_message_set_no_reply(call, TRUE);
        send_message(call);
        dbus_connection_flush(bus);
        return 0;
    }
    // The tray can start after the app, or start again.
    dbus_bus_add_match(bus, "type='signal',sender='org.freedesktop.DBus',member='NameOwnerChanged',arg0='" WATCHER "'", NULL);
    is_shown = dbus_bus_name_has_owner(bus, WATCHER, NULL);
    if (is_shown) add_to_tray();
    return 1;
}

int32_t hemowake_tray_is_shown(void) {
    return is_shown;
}

static void add_variant(DBusMessageIter *to, const char *signature, const void *value) {
    DBusMessageIter variant;
    dbus_message_iter_open_container(to, DBUS_TYPE_VARIANT, signature, &variant);
    dbus_message_iter_append_basic(&variant, signature[0], value);
    dbus_message_iter_close_container(to, &variant);
}

// Whether a drop covers a point, which is measured from the middle of its round part. `size` is the radius of that.
static bool drop_covers(float x, float y, float size) {
    if (x * x + y * y <= size * size) return true;
    // The sides run from the tip to where they touch the round part.
    float below_tip = y + size * 1.85f;
    return below_tip >= 0 && below_tip <= size * 1.31f && (x < 0 ? -x : x) <= below_tip * 0.643f;
}

// Draws the icon as 0xAARRGGBB in network order: a full drop while awake, and its outline otherwise.
static void add_icon(DBusMessageIter *to) {
    dbus_int32_t size = ICON_SIZE;
    uint8_t bytes[ICON_SIZE * ICON_SIZE * 4];
    const uint8_t *start = bytes;
    for (int i = 0; i < size * size; i++) {
        int covered = 0;
        for (int part = 0; part < 16; part++) {
            float x = (float)(i % size) + (float)(part % 4) / 4 + 0.125f - 16;
            float y = (float)(i / size) + (float)(part / 4) / 4 + 0.125f - 20;
            covered += drop_covers(x, y, 10) && (is_awake || !drop_covers(x, y, 7));
        }
        bytes[i * 4] = (uint8_t)(covered * 255 / 16);
        bytes[i * 4 + 1] = 0xe5;
        bytes[i * 4 + 2] = 0x38;
        bytes[i * 4 + 3] = 0x3b;
    }
    DBusMessageIter icons, icon, data;
    dbus_message_iter_open_container(to, DBUS_TYPE_ARRAY, "(iiay)", &icons);
    dbus_message_iter_open_container(&icons, DBUS_TYPE_STRUCT, NULL, &icon);
    dbus_message_iter_append_basic(&icon, DBUS_TYPE_INT32, &size);
    dbus_message_iter_append_basic(&icon, DBUS_TYPE_INT32, &size);
    dbus_message_iter_open_container(&icon, DBUS_TYPE_ARRAY, "y", &data);
    dbus_message_iter_append_fixed_array(&data, DBUS_TYPE_BYTE, &start, sizeof(bytes));
    dbus_message_iter_close_container(&icon, &data);
    dbus_message_iter_close_container(&icons, &icon);
    dbus_message_iter_close_container(to, &icons);
}

static const struct { const char *owner, *name, *signature, *text; dbus_uint32_t number; } properties[] = {
    {ITEM, "Category", "s", "SystemServices", 0},
    {ITEM, "Id", "s", "hemowake", 0},
    {ITEM, "Title", "s", "Hemowake", 0},
    {ITEM, "Status", "s", "Active", 0},
    {ITEM, "IconName", "s", "", 0},
    {ITEM, "IconPixmap", "a(iiay)", NULL, 0},
    {ITEM, "ToolTip", "(sa(iiay)ss)", NULL, 0},
    {ITEM, "ItemIsMenu", "b", NULL, 1},
    {ITEM, "Menu", "o", MENU_PATH, 0},
    {MENU, "Version", "u", NULL, 3},
    {MENU, "TextDirection", "s", "ltr", 0},
    {MENU, "Status", "s", "normal", 0},
};
#define PROPERTY_COUNT (sizeof(properties) / sizeof(properties[0]))

static void add_property(DBusMessageIter *to, size_t i) {
    const char *signature = properties[i].signature, *empty = "", *tip = TIP(is_awake);
    if (properties[i].text) {
        add_variant(to, signature, &properties[i].text);
        return;
    }
    if (signature[1] == 0) {
        add_variant(to, signature, &properties[i].number);
        return;
    }
    DBusMessageIter variant, about, icons;
    dbus_message_iter_open_container(to, DBUS_TYPE_VARIANT, signature, &variant);
    if (signature[0] == 'a') {
        add_icon(&variant);
    } else {
        dbus_message_iter_open_container(&variant, DBUS_TYPE_STRUCT, NULL, &about);
        dbus_message_iter_append_basic(&about, DBUS_TYPE_STRING, &empty);
        dbus_message_iter_open_container(&about, DBUS_TYPE_ARRAY, "(iiay)", &icons);
        dbus_message_iter_close_container(&about, &icons);
        dbus_message_iter_append_basic(&about, DBUS_TYPE_STRING, &tip);
        dbus_message_iter_append_basic(&about, DBUS_TYPE_STRING, &empty);
        dbus_message_iter_close_container(&variant, &about);
    }
    dbus_message_iter_close_container(to, &variant);
}

static DBusMessage *answer_properties(DBusMessage *call) {
    const char *owner = "", *name = "";
    DBusMessage *reply = dbus_message_new_method_return(call);
    DBusMessageIter to, all, entry;
    dbus_message_iter_init_append(reply, &to);
    if (dbus_message_is_method_call(call, PROPERTIES, "GetAll")
        && dbus_message_get_args(call, NULL, DBUS_TYPE_STRING, &owner, DBUS_TYPE_INVALID)) {
        dbus_message_iter_open_container(&to, DBUS_TYPE_ARRAY, "{sv}", &all);
        for (size_t i = 0; i < PROPERTY_COUNT; i++) {
            if (strcmp(owner, properties[i].owner) != 0) continue;
            dbus_message_iter_open_container(&all, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
            dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &properties[i].name);
            add_property(&entry, i);
            dbus_message_iter_close_container(&all, &entry);
        }
        dbus_message_iter_close_container(&to, &all);
        return reply;
    }
    if (dbus_message_is_method_call(call, PROPERTIES, "Get")
        && dbus_message_get_args(call, NULL, DBUS_TYPE_STRING, &owner, DBUS_TYPE_STRING, &name, DBUS_TYPE_INVALID)) {
        for (size_t i = 0; i < PROPERTY_COUNT; i++) {
            if (strcmp(owner, properties[i].owner) != 0 || strcmp(name, properties[i].name) != 0) continue;
            add_property(&to, i);
            return reply;
        }
    }
    dbus_message_unref(reply);
    return dbus_message_new_error(call, DBUS_ERROR_UNKNOWN_PROPERTY, "No such property.");
}

static void add_detail(DBusMessageIter *all, const char *name, const char *signature, const void *value) {
    DBusMessageIter entry;
    dbus_message_iter_open_container(all, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
    dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &name);
    add_variant(&entry, signature, value);
    dbus_message_iter_close_container(all, &entry);
}

static bool has_submenu(int line) {
    return !lines[line].is_nested && line + 1 < line_count && lines[line + 1].is_nested;
}

// Adds an item with its details: `(ia{sv})`, or `(ia{sv}av)` with what is below it for a layout.
static void add_item(DBusMessageIter *to, dbus_int32_t id, bool is_layout) {
    DBusMessageIter item, all, children, child;
    int line = id - 1;
    dbus_message_iter_open_container(to, DBUS_TYPE_STRUCT, NULL, &item);
    dbus_message_iter_append_basic(&item, DBUS_TYPE_INT32, &id);
    dbus_message_iter_open_container(&item, DBUS_TYPE_ARRAY, "{sv}", &all);
    if (id == 0 || has_submenu(line)) add_detail(&all, "children-display", "s", &(const char *){"submenu"});
    if (id > 0 && lines[line].mark == MARK_SEPARATOR) {
        add_detail(&all, "type", "s", &(const char *){"separator"});
    } else if (id > 0) {
        dbus_bool_t is_enabled = lines[line].mark != MARK_DISABLED;
        dbus_int32_t state = lines[line].mark == MARK_CHECKED;
        add_detail(&all, "label", "s", &(const char *){lines[line].label});
        add_detail(&all, "enabled", "b", &is_enabled);
        if (lines[line].mark != ' ') {
            add_detail(&all, "toggle-type", "s", &(const char *){"checkmark"});
            add_detail(&all, "toggle-state", "i", &state);
        }
    }
    dbus_message_iter_close_container(&item, &all);
    if (is_layout) {
        dbus_message_iter_open_container(&item, DBUS_TYPE_ARRAY, "v", &children);
        for (int i = id; i < line_count && (id == 0 || (has_submenu(line) && lines[i].is_nested)); i++) {
            if (id == 0 && lines[i].is_nested) continue;
            dbus_message_iter_open_container(&children, DBUS_TYPE_VARIANT, "(ia{sv}av)", &child);
            add_item(&child, i + 1, true);
            dbus_message_iter_close_container(&children, &child);
        }
        dbus_message_iter_close_container(&item, &children);
    }
    dbus_message_iter_close_container(to, &item);
}

// Reads the `isvu` of a menu event.
static void take_event(DBusMessageIter *from) {
    dbus_int32_t id;
    const char *event;
    if (dbus_message_iter_get_arg_type(from) != DBUS_TYPE_INT32) return;
    dbus_message_iter_get_basic(from, &id);
    if (!dbus_message_iter_next(from) || dbus_message_iter_get_arg_type(from) != DBUS_TYPE_STRING) return;
    dbus_message_iter_get_basic(from, &event);
    if (id > 0 && id <= line_count && strcmp(event, "clicked") == 0) news = id - 1;
}

static DBusMessage *answer_menu(DBusMessage *call) {
    const char *member = dbus_message_get_member(call);
    DBusMessage *reply = dbus_message_new_method_return(call);
    DBusMessageIter to, from, list, event;
    dbus_bool_t needs_update = FALSE;
    dbus_message_iter_init_append(reply, &to);
    dbus_message_iter_init(call, &from);
    if (strcmp(member, "GetLayout") == 0) {
        dbus_int32_t id = 0;
        if (dbus_message_iter_get_arg_type(&from) == DBUS_TYPE_INT32) dbus_message_iter_get_basic(&from, &id);
        if (id < 0 || id > line_count) id = 0;
        dbus_message_iter_append_basic(&to, DBUS_TYPE_UINT32, &revision);
        add_item(&to, id, true);
    } else if (strcmp(member, "GetGroupProperties") == 0) {
        dbus_message_iter_open_container(&to, DBUS_TYPE_ARRAY, "(ia{sv})", &list);
        for (int id = 0; id <= line_count; id++) add_item(&list, id, false);
        dbus_message_iter_close_container(&to, &list);
    } else if (strcmp(member, "Event") == 0) {
        take_event(&from);
    } else if (strcmp(member, "AboutToShow") == 0) {
        dbus_message_iter_append_basic(&to, DBUS_TYPE_BOOLEAN, &needs_update);
    } else if (strcmp(member, "EventGroup") == 0 || strcmp(member, "AboutToShowGroup") == 0) {
        if (member[0] == 'E' && dbus_message_iter_get_arg_type(&from) == DBUS_TYPE_ARRAY) {
            dbus_message_iter_recurse(&from, &list);
            for (; dbus_message_iter_get_arg_type(&list) == DBUS_TYPE_STRUCT; dbus_message_iter_next(&list)) {
                dbus_message_iter_recurse(&list, &event);
                take_event(&event);
            }
        }
        // The items that could not be found, and for AboutToShowGroup the ones that changed as well.
        for (int i = member[0] == 'E'; i < 2; i++) {
            dbus_message_iter_open_container(&to, DBUS_TYPE_ARRAY, "i", &list);
            dbus_message_iter_close_container(&to, &list);
        }
    } else {
        dbus_message_unref(reply);
        return dbus_message_new_error(call, DBUS_ERROR_UNKNOWN_METHOD, "No such method.");
    }
    return reply;
}

static void handle(DBusMessage *message) {
    const char *name, *old, *now;
    // The user signed out, and the lock that keeps the computer awake ends with the process.
    if (dbus_message_is_signal(message, DBUS_INTERFACE_LOCAL, "Disconnected")) exit(0);
    if (dbus_message_is_signal(message, DBUS_INTERFACE_DBUS, "NameOwnerChanged")) {
        if (dbus_message_get_args(message, NULL, DBUS_TYPE_STRING, &name, DBUS_TYPE_STRING, &old, DBUS_TYPE_STRING, &now,
                                  DBUS_TYPE_INVALID)) {
            is_shown = now[0] != 0;
            if (is_shown) add_to_tray();
            // Without a tray, the app has to offer something else.
            if (news == NOTHING) news = CHANGED;
        }
        return;
    }
    if (dbus_message_get_type(message) != DBUS_MESSAGE_TYPE_METHOD_CALL) return;
    if (dbus_message_is_method_call(message, APP_NAME, "Open")) {
        news = OPENED;
        if (!dbus_message_get_no_reply(message)) send_message(dbus_message_new_method_return(message));
    } else if (dbus_message_has_interface(message, PROPERTIES)) {
        send_message(answer_properties(message));
    } else if (dbus_message_has_interface(message, MENU)) {
        send_message(answer_menu(message));
    } else {
        send_message(dbus_message_new_error(message, DBUS_ERROR_UNKNOWN_METHOD, "No such method."));
    }
}

void hemowake_tray_set(const uint8_t *menu, size_t menu_len, int32_t is_awake_now) {
    char next[sizeof(menu_text)];
    snprintf(next, sizeof(next), "%.*s", (int)menu_len, (const char *)menu);
    if (strcmp(next, menu_text) == 0) return;
    strcpy(menu_text, next);
    is_awake = is_awake_now != 0;
    line_count = 0;
    char *rest = NULL;
    for (char *line = strtok_r(next, "\n", &rest); line && line_count < MAX_LINES; line = strtok_r(NULL, "\n", &rest)) {
        if (strlen(line) < 2) continue;
        lines[line_count].is_nested = line[0] == '1';
        lines[line_count].mark = line[1];
        snprintf(lines[line_count++].label, sizeof(lines[0].label), "%s", line + 2);
    }
    revision++;
    dbus_int32_t root = 0;
    DBusMessage *changed = dbus_message_new_signal(MENU_PATH, MENU, "LayoutUpdated");
    dbus_message_append_args(changed, DBUS_TYPE_UINT32, &revision, DBUS_TYPE_INT32, &root, DBUS_TYPE_INVALID);
    send_message(changed);
    send_message(dbus_message_new_signal(ITEM_PATH, ITEM, "NewIcon"));
    send_message(dbus_message_new_signal(ITEM_PATH, ITEM, "NewToolTip"));
}

int32_t hemowake_tray_poll(void) {
    if (hemowake_power_drain() && news == NOTHING) news = CHANGED;
    dbus_connection_read_write(bus, 0);
    for (DBusMessage *message; (message = dbus_connection_pop_message(bus)); dbus_message_unref(message)) handle(message);
    dbus_connection_flush(bus);
    int32_t code = news;
    news = NOTHING;
    return code;
}

int32_t hemowake_tray_wait(int32_t ms) {
    int32_t code = hemowake_tray_poll();
    if (code != NOTHING) return code;
    struct pollfd from[2] = {{.events = POLLIN}, {.fd = hemowake_power_socket(), .events = POLLIN}};
    dbus_connection_get_unix_fd(bus, &from[0].fd);
    poll(from, 2, ms);
    return hemowake_tray_poll();
}
