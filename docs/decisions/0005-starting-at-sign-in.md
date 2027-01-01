# 0005. Starting at Sign-In

- Status: Accepted
- Date: 2027-01-01

## Context

The user wants Hemowake in the tray after signing in, without a window in the way. Snapfang already does this with a command and a file for each system.

The app then lives only in the tray. GNOME turns off its extension for the tray while the screen is locked, and Hemowake used to quit when the tray went away. With the lock for the lid on, closing a laptop with GNOME would have let it sleep.

## Decision

Follow Snapfang. The command `hemowake tray` starts without the window, and [`login.blood`](../../src/platform/login.blood) writes what the system reads:

- **macOS**: `~/Library/LaunchAgents/me.dennise.hemowake.plist`.
- **Linux**: `~/.config/autostart/hemowake.desktop`.

Unlike in Snapfang, that file is the only record, and no setting is saved beside it. Desktops such as KDE Plasma can delete it, and the switch then still says what is true.

Hemowake waits up to ten seconds for a tray that loads later, and then opens the window instead. Once it is in the tray, it goes on when the tray goes away, and returns to it later.

## Consequences

- It is off by default, and Hemowake still starts turned off.
- The file holds the path of the app, so it breaks when the app moves, until the user turns the switch off and on again.
- Turning Hemowake off in the login items of macOS does not change the switch.
- Deleting the app leaves the file behind, where it does nothing.
- When the user turns off the tray for good while Hemowake is in it, only opening the app again leads back to it.
