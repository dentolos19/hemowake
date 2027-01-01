# Design System

The look of [Snapfang](https://github.com/dentolos19/snapfang), a camera viewfinder in a dark room, with red in the place of its orange. It looks the same on every system.

## Layout

- **Bar**: The name, and on the right a message when something went wrong. macOS draws its window buttons over it, so it is 52 points high. Linux keeps its own title bar above it, unless the desktop draws none, as GNOME does on Wayland. There the bar moves the window and has Minimize and Close.
- **Deck**: One card between the corners of a viewfinder, on a dotted background. From top to bottom it has the main switch, the timer, the low battery, the lock, and the start at sign-in.
- **Tip**: One line below the deck that says what closing the window does.

The corners and the drop turn red while the computer stays awake, so the state shows from across the room.

## Logo

A red drop with an open eye, on the color of the bar.

- [`icon.svg`](icon.svg) is the source. Everything below is made from it, so change them together.
- [`packaging/macos/icon.icns`](packaging/macos/icon.icns) holds the logo at 824 of 1024 pixels, the size macOS expects.
- [`banner.png`](docs/banner.png) shows the drop without the background.

## Tray

- The icon is the drop without the eye, as an outline while off and full while on. It takes the color of the menu bar on macOS. Linux shows it on hover in words as well.
- The menu has the switch with the time it ends, the timer, the lock, the low battery, the start at sign-in, Show Hemowake, and Quit Hemowake. It uses Title Case, and the window uses sentence case.

## Behavior

- A time is typed in hours and minutes, or changed with the arrow keys. It counts on Return, on a click somewhere else, and when the window closes. Escape takes it back.
- More than 59 minutes become hours.
- A new time turns the timer on, but not Hemowake. While Hemowake is on, the time starts over.
- The switch cannot be turned on while the battery is too low, and says why.
- Each row says what it does right now, and not what it is for.

## Colors

The colors are in [`style.blood`](src/style.blood).

- **Red**: Only what is on or chosen, and a number that cannot be used.
- **Grays**: Everything else.
