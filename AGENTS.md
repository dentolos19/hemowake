# Agent Instructions

Hemowake is a desktop app that keeps the computer awake on macOS and Linux, also with the lid closed. It is a [Blood](https://github.com/anomalyco/blood) package (`package.blood` and `.blood` files).

## Commands

- `just check`: Type check and lint. Blood has no formatter yet.
- `just test`: Run every test. They draw without a visible window and never keep the computer awake.
- `just install`: Build the app and install it for the current user.
- `just package`: Build the installers and the archive for the current system into `dist/`. The `App Build` workflow runs it on each system and releases the files.
- `blood guide`: Show the language's syntax and laws. `blood guide std` lists the standard library, and `blood guide list` lists every topic.

## Rules

- Read Blood's guides before you write Blood. The language is new, changes often, and is not what you remember.
- Use `native` only for what Blood cannot do, and decide what happens in `src`. Keep the menu and the window the same on every system.
- On macOS, everything that holds the lid has to go through the guard, because the system does not let go of it when the app ends. See [0002](docs/decisions/0002-the-lid-on-macos.md).
- Set `HOME` to a temporary folder when you run the app, and quit a running Hemowake first, because a second one only shows the window of the first. Make sure that none is left, or the computer of the user stays awake.
- Do not close the lid, lock the screen, or turn it off in a test. Ask the user to do it.

## Documentation

- [Product Specifications](PRODUCT.md)
- [Design System](DESIGN.md)
- [Documentation Guidelines](docs/README.md)
- [Usage Guide](docs/guides/usage.md)
- [Local Development](docs/guides/development.md)
- [Releases](docs/guides/releases.md)
