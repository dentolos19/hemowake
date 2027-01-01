# Usage Guide

## Options

- **Keep Awake**: Keeps the computer awake and the screen on and unlocked. It is always off when Hemowake starts.
- **Turn Off After**: Turns it off after a time. Type the hours and minutes in the window, and use the switch beside them or the menu to go without. A new time starts over when Hemowake is already on.
- **Turn Off at Low Battery**: Turns it off when the battery falls to this charge. It only counts without the charger.
- **Lock When Lid Closes**: Locks the screen when you close the lid. Without it, the screen only turns off, and your system decides when it locks.
- **Start When You Sign In**: Starts Hemowake in the menu bar or system tray without its window, and turned off. After moving the app, turn this off and on again. Turn it off before you delete the app.

Closing the window keeps Hemowake in the menu bar or system tray. Open the app again, or choose **Show Hemowake** in its menu, to get the window back.

## With the Lid Closed

The screen turns off and everything else goes on. When Hemowake turns off while the lid is closed, the computer sleeps as usual. Do not put a running laptop into a bag, because it gets hot there.

With another display connected, closing the lid neither locks nor turns off anything.

## Linux Desktops

- **GNOME**: Shows the tray icon only with the [AppIndicator extension](https://extensions.gnome.org/extension/615/appindicator-support/), which Ubuntu comes with. On Fedora, run `sudo dnf install gnome-shell-extension-appindicator`, sign out and in again, and turn it on in the Extensions app. Without it, Hemowake ends when you close its window, and shows its window when it starts at sign-in. GNOME hides the icon while the screen is locked, and Hemowake goes on.
- **KDE Plasma**: Shows the tray icon by itself. Staying awake with the lid closed needs systemd 257 or newer, which `systemctl --version` shows.
- **Others**: Need systemd or elogind, and a tray that supports StatusNotifierItem. The battery needs UPower.

When the menu says **Refused by the System**, your system does not let apps block sleep. `systemd-inhibit --list` shows what blocks it right now.
