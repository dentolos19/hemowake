// The tray icon, and what keeps the computer awake. Blood has neither.
// src/platform declares these functions and decides what happens.
#pragma once
#include <stddef.h>
#include <stdint.h>

// What the two functions below return apart from a line of the menu: nothing, a change of the lid or the battery, and that
// the user opened the app again.
enum { NOTHING = -1, CHANGED = -2, OPENED = -3 };

// Adds the icon. Returns 0 when Hemowake already runs, which then hears `OPENED`, and -1 without a desktop.
int32_t hemowake_tray_open(void);
// Whether the user has a tray that shows the icon.
int32_t hemowake_tray_is_shown(void);
// Each line of `menu` is "0" or "1" when it belongs to the submenu above, one of the marks below, and a label.
void hemowake_tray_set(const uint8_t *menu, size_t menu_len, int32_t is_awake);
// What happened since the last call. For the time while a window of Blood waits for input.
int32_t hemowake_tray_poll(void);
// Waits for something to happen, at most `ms` milliseconds, or without an end when that is negative.
int32_t hemowake_tray_wait(int32_t ms);

// A space marks an item that only does something. All but that and the separator can be on.
enum { MARK_CHECKED = 'x', MARK_UNCHECKED = 'o', MARK_DISABLED = '~', MARK_SEPARATOR = '-' };

// Keeps the computer awake at 1, also with the lid shut, and the screen on and unlocked as well at 2. Lets go at 0.
// Returns 0 when the system refuses.
int32_t hemowake_power_hold(int32_t level);
// Whether the lid is shut and no other display is in use.
int32_t hemowake_power_is_shut(void);
// The charge in percent, or -1 when the computer does not run on its battery.
int32_t hemowake_power_battery(void);
// Turns the screen off behind a shut lid, and can lock it.
void hemowake_power_shut(int32_t is_locking);
// Runs in a process of its own on macOS, and lets the lid sleep again once the app is gone.
void hemowake_power_guard(void);

// Whether the window has to draw its own title bar, which GNOME leaves to it on Wayland.
int32_t hemowake_frame_is_own(void);
// Moves the window with the pointer that is held down at 0, and minimizes it at 1. Only for a window that is open.
void hemowake_frame_act(int32_t act);

#define TIP(is_awake) ((is_awake) ? "Hemowake is keeping the computer awake" : "Hemowake is off")

#ifdef __APPLE__
// Ends the wait, and closes the menu as well when it cannot wait for that.
void hemowake_tray_wake(bool is_urgent);
// Wakes the app when the lid or the power changes.
void hemowake_power_watch(void);
#else
#include <dbus/dbus.h>
// The connection to the desktop of the user.
DBusConnection *hemowake_tray_bus(void);
// Connects to the system. Returns what to wait for, or -1.
int hemowake_power_socket(void);
// Forgets what the system sent, because its state is read again anyway. Returns whether there was anything.
bool hemowake_power_drain(void);
#endif
