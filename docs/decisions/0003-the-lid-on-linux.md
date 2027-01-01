# 0003. The Lid on Linux

- Status: Accepted
- Date: 2027-01-01

## Context

systemd-logind puts the computer to sleep when the lid closes, and GNOME and KDE Plasma take part in that in different ways. Each desktop also blanks and locks the screen by itself.

## Decision

- Hold one lock of logind for `sleep`, `idle`, and `handle-lid-switch`. It ends with the app, also after a crash. KDE Plasma ignores the one for the lid, and is stopped by the one for sleep.
- Keep the screen on with `org.freedesktop.ScreenSaver`, which both desktops have, only while the lid is open.
- Look for other displays in `/sys/class/drm`, because what logind calls docked leaves them out in newer versions.
- On KDE Plasma, ask logind to sleep when Hemowake turns off behind a closed lid. KDE only looks at the lid when it moves.

## Consequences

- No password. A system can forbid it with a rule, and the switch then says so.
- Before systemd 257, KDE Plasma still sleeps when the lid closes.
- Hemowake also blocks the Sleep command of the desktop while it is on.
- This was tested with stand-ins for these services, and not yet on a laptop with either desktop.
