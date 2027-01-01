# 0001. Blood with a Little Native Code

- Status: Accepted
- Date: 2027-01-01

## Context

Hemowake should be one small app for macOS and Linux, built like Snapfang. Blood 0.0.30 has windows, but no tray and nothing that keeps a computer awake.

## Decision

Write the app in Blood. What it lacks is C and Objective-C in `native`, one file for each system, behind the functions of `hemowake.h`. The menu, the window, and every decision stay in Blood, so the systems cannot drift apart.

The tray and the title bar for GNOME started as copies of those in Snapfang, and only have what Hemowake needs.

## Consequences

- Blood does not check the native code. Keep it to what Blood cannot do.
- A fix in the tray of one app may be needed in the other.
- Building on Linux needs the D-Bus headers. The app does not build without them.
