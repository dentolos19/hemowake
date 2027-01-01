// Moves and minimizes a window that has to draw its own title bar, because GNOME on Wayland draws none.
// Blood cannot do this yet (https://github.com/anomalyco/blood/issues/1901), and does not give out what Wayland needs for
// it. Blood hands every object it listens to over to `wl_proxy_add_listener`, so the one below stands in for the one of
// libwayland, notes the objects of the window, and passes everything on. Snapfang does the same.
#define _GNU_SOURCE
#include "hemowake.h"
#include <dlfcn.h>
#include <string.h>

struct wl_proxy;
typedef void (*Handler)(void);
typedef void (*ButtonHandler)(void *, struct wl_proxy *, uint32_t, uint32_t, uint32_t, uint32_t);

// Places in the protocols of Wayland, which never change.
enum { POINTER_BUTTON = 3, POINTER_HANDLERS = 9, MOVE = 5, SET_MINIMIZED = 13 };

static struct wl_proxy *toplevel, *seat, *last_seat;
static uint32_t press;
static bool is_decorated;
static Handler pointer_handlers[POINTER_HANDLERS];
static ButtonHandler on_button;

static struct {
    int (*add)(struct wl_proxy *, Handler *, void *);
    const char *(*class_of)(struct wl_proxy *);
    uint32_t (*version)(struct wl_proxy *);
    struct wl_proxy *(*send)(struct wl_proxy *, uint32_t, const void *, uint32_t, uint32_t, ...);
} wayland;

static void note_button(void *window, struct wl_proxy *pointer, uint32_t serial, uint32_t time, uint32_t button, uint32_t is_down) {
    if (is_down) press = serial;
    on_button(window, pointer, serial, time, button, is_down);
}

__attribute__((visibility("default"))) int wl_proxy_add_listener(struct wl_proxy *proxy, Handler *handlers, void *window) {
    if (!wayland.add) {
        wayland.class_of = dlsym(RTLD_NEXT, "wl_proxy_get_class");
        wayland.version = dlsym(RTLD_NEXT, "wl_proxy_get_version");
        wayland.send = dlsym(RTLD_NEXT, "wl_proxy_marshal_flags");
        wayland.add = dlsym(RTLD_NEXT, "wl_proxy_add_listener");
    }
    const char *class = wayland.class_of(proxy);
    if (strcmp(class, "wl_seat") == 0) {
        last_seat = proxy;
    } else if (strcmp(class, "wl_pointer") == 0) {
        memcpy(pointer_handlers, handlers, sizeof(pointer_handlers));
        on_button = (ButtonHandler)handlers[POINTER_BUTTON];
        pointer_handlers[POINTER_BUTTON] = (Handler)note_button;
        handlers = pointer_handlers;
    } else if (strcmp(class, "xdg_toplevel") == 0) {
        // Only one window is open at a time, and each has a seat of its own that it got right before this.
        toplevel = proxy;
        seat = last_seat;
        is_decorated = false;
    } else if (strcmp(class, "zxdg_toplevel_decoration_v1") == 0) {
        // Only desktops that draw title bars have these, and Blood asks them for one.
        is_decorated = true;
    }
    return wayland.add(proxy, handlers, window);
}

int32_t hemowake_frame_is_own(void) {
    return toplevel && !is_decorated;
}

void hemowake_frame_act(int32_t act) {
    if (!toplevel || !seat) return;
    uint32_t version = wayland.version(toplevel);
    if (act == 0) {
        wayland.send(toplevel, MOVE, NULL, version, 0, seat, press);
    } else {
        wayland.send(toplevel, SET_MINIMIZED, NULL, version, 0);
    }
}
