# Product Specifications

## Purpose

Keep a computer awake with one switch, also with the lid closed, and in the same way on macOS and Linux.

## Users

People who leave something running on a laptop, such as a download, a build, or an agent, and want to close it.

## Core Features

- **One Switch**: Keeps the computer awake and the screen on. With the lid closed, the screen turns off and the computer keeps working.
- **Timer**: Turns it off after a time that the user types, from one minute up to 23 hours and 59 minutes.
- **Low Battery**: Turns it off at 5, 10, 20, or 30 percent without the charger, or never.
- **Lock**: Locks the screen when the lid closes, unless the user does not want that.
- **Start at Sign-In**: Starts in the tray without its window when the user signs in, if the user wants that.
- **Always in Reach**: The app stays in the tray when its window closes, and its menu has everything but the length of the timer.

## Scope

- Hemowake always starts turned off, also at sign-in, so that the computer never stays awake without the user knowing. Everything else is remembered.
- With another display in use, a closed lid changes nothing, and the screen stays on and unlocked.
- On KDE Plasma, a closed lid needs systemd 257 or newer.
- On GNOME, the tray icon needs the AppIndicator extension. Without a tray, the app lives as long as its window.

### Out of Scope

- Windows.
- Keyboard shortcuts, schedules, and rules for apps or networks.
