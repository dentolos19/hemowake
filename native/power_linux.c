// systemd-logind keeps the computer awake, the desktop keeps the screen on, and UPower knows the battery.
#define _GNU_SOURCE
#include "hemowake.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define LOGIN "org.freedesktop.login1"
#define LOGIN_PATH "/org/freedesktop/login1"
#define LOGIN_MANAGER "org.freedesktop.login1.Manager"
#define SCREEN "org.freedesktop.ScreenSaver"
#define SCREEN_PATH "/org/freedesktop/ScreenSaver"
#define UPOWER "org.freedesktop.UPower"
#define UPOWER_PATH "/org/freedesktop/UPower"
#define UPOWER_DEVICE "/org/freedesktop/UPower/devices/DisplayDevice"
#define PROPERTIES "org.freedesktop.DBus.Properties"
#define TIMEOUT_MS 2000

static DBusConnection *system_bus;

int hemowake_power_socket(void) {
    if (!system_bus) {
        system_bus = dbus_bus_get_private(DBUS_BUS_SYSTEM, NULL);
        if (!system_bus) return -1;
        dbus_connection_set_exit_on_disconnect(system_bus, FALSE);
        static const char changed[] = "type='signal',interface='" PROPERTIES "',member='PropertiesChanged',";
        static const char *const places[] = {"path='" LOGIN_PATH "'", "path='" UPOWER_PATH "'", "path='" UPOWER_DEVICE "'"};
        for (int i = 0; i < 3; i++) {
            char rule[256];
            snprintf(rule, sizeof(rule), "%s%s", changed, places[i]);
            dbus_bus_add_match(system_bus, rule, NULL);
        }
        dbus_connection_flush(system_bus);
    }
    int found = -1;
    return dbus_connection_get_is_connected(system_bus) && dbus_connection_get_unix_fd(system_bus, &found) ? found : -1;
}

bool hemowake_power_drain(void) {
    if (hemowake_power_socket() < 0) return false;
    bool is_changed = false;
    dbus_connection_read_write(system_bus, 0);
    for (DBusMessage *message; (message = dbus_connection_pop_message(system_bus)); dbus_message_unref(message)) is_changed = true;
    return is_changed;
}

// Sends `call`, lets go of it, and waits for the answer. Returns NULL when there is none.
static DBusMessage *ask(DBusConnection *bus, DBusMessage *call) {
    DBusMessage *reply = bus ? dbus_connection_send_with_reply_and_block(bus, call, TIMEOUT_MS, NULL) : NULL;
    dbus_message_unref(call);
    return reply;
}

static bool read_property(const char *owner, const char *path, const char *interface, const char *name, int type, void *into) {
    if (hemowake_power_socket() < 0) return false;
    DBusMessage *call = dbus_message_new_method_call(owner, path, PROPERTIES, "Get");
    dbus_message_append_args(call, DBUS_TYPE_STRING, &interface, DBUS_TYPE_STRING, &name, DBUS_TYPE_INVALID);
    DBusMessage *reply = ask(system_bus, call);
    if (!reply) return false;
    DBusMessageIter from, value;
    bool is_found = dbus_message_iter_init(reply, &from) && dbus_message_iter_get_arg_type(&from) == DBUS_TYPE_VARIANT;
    if (is_found) {
        dbus_message_iter_recurse(&from, &value);
        is_found = dbus_message_iter_get_arg_type(&value) == type;
        if (is_found) dbus_message_iter_get_basic(&value, into);
    }
    dbus_message_unref(reply);
    return is_found;
}

// Returns the lock, which lasts until it is closed, also by the end of the process.
static int take_lock(void) {
    if (hemowake_power_socket() < 0) return -1;
    // GNOME looks at the lid lock. KDE Plasma does not, and only the one for sleep stops it.
    const char *what = "sleep:idle:handle-lid-switch", *who = "Hemowake", *why = "Keeping the computer awake", *mode = "block";
    DBusMessage *call = dbus_message_new_method_call(LOGIN, LOGIN_PATH, LOGIN_MANAGER, "Inhibit");
    dbus_message_append_args(call, DBUS_TYPE_STRING, &what, DBUS_TYPE_STRING, &who, DBUS_TYPE_STRING, &why,
                             DBUS_TYPE_STRING, &mode, DBUS_TYPE_INVALID);
    DBusMessage *reply = ask(system_bus, call);
    int lock = -1;
    if (reply) {
        dbus_message_get_args(reply, NULL, DBUS_TYPE_UNIX_FD, &lock, DBUS_TYPE_INVALID);
        dbus_message_unref(reply);
    }
    return lock;
}

// Keeps the desktop from blanking and locking the screen.
static void hold_screen(bool is_held) {
    static bool is_asked;
    static dbus_uint32_t cookie;
    if (is_held == is_asked) return;
    is_asked = is_held;
    DBusMessage *call = dbus_message_new_method_call(SCREEN, SCREEN_PATH, SCREEN, is_held ? "Inhibit" : "UnInhibit");
    if (is_held) {
        const char *who = "Hemowake", *why = "Keeping the screen on";
        dbus_message_append_args(call, DBUS_TYPE_STRING, &who, DBUS_TYPE_STRING, &why, DBUS_TYPE_INVALID);
    } else {
        dbus_message_append_args(call, DBUS_TYPE_UINT32, &cookie, DBUS_TYPE_INVALID);
    }
    DBusMessage *reply = ask(hemowake_tray_bus(), call);
    if (!reply) return;
    if (is_held) dbus_message_get_args(reply, NULL, DBUS_TYPE_UINT32, &cookie, DBUS_TYPE_INVALID);
    dbus_message_unref(reply);
}

int32_t hemowake_power_hold(int32_t level) {
    static int lock = -1;
    hold_screen(level >= 2);
    if (level > 0) {
        if (lock < 0) lock = take_lock();
        return lock >= 0;
    }
    if (lock < 0) return 1;
    close(lock);
    lock = -1;
    // KDE Plasma only looks at the lid when it moves. The others notice by themselves that it is shut.
    const char *desktop = getenv("XDG_CURRENT_DESKTOP");
    if (desktop && strstr(desktop, "KDE") && hemowake_power_is_shut()) {
        dbus_bool_t can_ask = FALSE;
        DBusMessage *call = dbus_message_new_method_call(LOGIN, LOGIN_PATH, LOGIN_MANAGER, "Suspend");
        dbus_message_append_args(call, DBUS_TYPE_BOOLEAN, &can_ask, DBUS_TYPE_INVALID);
        DBusMessage *reply = ask(system_bus, call);
        if (reply) dbus_message_unref(reply);
    }
    return 1;
}

// Looks for a display that is not built in. What logind calls docked left those out in some versions.
static bool has_other_display(void) {
    DIR *folder = opendir("/sys/class/drm");
    if (!folder) return false;
    bool is_found = false;
    for (struct dirent *entry; !is_found && (entry = readdir(folder));) {
        const char *name = strchr(entry->d_name, '-');
        if (!name || strncmp(name, "-eDP", 4) == 0 || strncmp(name, "-LVDS", 5) == 0 || strncmp(name, "-DSI", 4) == 0) continue;
        char path[512], status[16] = "";
        snprintf(path, sizeof(path), "/sys/class/drm/%s/status", entry->d_name);
        FILE *file = fopen(path, "re");
        if (!file) continue;
        is_found = fgets(status, sizeof(status), file) && strcmp(status, "connected\n") == 0;
        fclose(file);
    }
    closedir(folder);
    return is_found;
}

int32_t hemowake_power_is_shut(void) {
    dbus_bool_t is_shut = FALSE;
    return read_property(LOGIN, LOGIN_PATH, LOGIN_MANAGER, "LidClosed", DBUS_TYPE_BOOLEAN, &is_shut) && is_shut && !has_other_display();
}

int32_t hemowake_power_battery(void) {
    dbus_bool_t is_used = FALSE;
    double charge = 0;
    if (!read_property(UPOWER, UPOWER_PATH, UPOWER, "OnBattery", DBUS_TYPE_BOOLEAN, &is_used) || !is_used) return -1;
    return read_property(UPOWER, UPOWER_DEVICE, UPOWER ".Device", "Percentage", DBUS_TYPE_DOUBLE, &charge) ? (int32_t)charge : -1;
}

void hemowake_power_shut(int32_t is_locking) {
    // The screen is no longer held by now, so the desktop blanks it by its own settings.
    if (!is_locking) return;
    DBusMessage *reply = ask(hemowake_tray_bus(), dbus_message_new_method_call(SCREEN, SCREEN_PATH, SCREEN, "Lock"));
    if (reply) dbus_message_unref(reply);
}

// The lock ends with the process by itself.
void hemowake_power_guard(void) {}
