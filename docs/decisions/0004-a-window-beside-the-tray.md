# 0004. A Window Beside the Tray

- Status: Accepted
- Date: 2027-01-01

## Context

The first plan had only a menu in the tray. GNOME shows no tray without an extension, and a menu cannot take text for a timer.

## Decision

Opening the app shows a window with every option, in the style of Snapfang. Closing it leaves the tray. The window is really closed and not hidden, so that nothing is drawn while it is away.

The user types the time of the timer in hours and minutes, and there is no list of times. The menu only turns that timer on and off.

## Consequences

- The app works on GNOME without the extension, for as long as its window is open.
- Linux needs the libraries of the window, such as Vulkan.
- Linux looks for news from the tray 20 times a second while the window is open, and never while it is closed.
