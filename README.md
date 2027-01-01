<img alt="Hemowake" src="docs/banner.png">

[![Download for macOS and Linux](https://img.shields.io/badge/Download-macOS_and_Linux-e5383b?style=flat-square)](https://github.com/dentolos19/hemowake/releases)

---

Hemowake keeps your computer awake on macOS and Linux, even with the lid closed. One switch, one timer, and nothing to learn.

> [!NOTE]
> Only preview builds are available, and they may be unstable.

<img alt="The window of Hemowake, turned on with a timer" src="docs/demo.png">

## Features

- **Lid**: Close the laptop, and your work goes on.
- **Timer**: Type how long it should stay awake.
- **Low Battery**: Turns itself off before the battery is empty.
- **Lock**: Locks the screen when you close the lid, if you want that.
- **Tray Icon**: Turn it on or off from the menu bar.
- **Start at Sign-In**: Have it ready in the menu bar when you sign in, if you want that.

## Installation

Download the file for your system from the [releases](https://github.com/dentolos19/hemowake/releases).

| System                            | File           | How to Install                                  |
| --------------------------------- | -------------- | ----------------------------------------------- |
| macOS (Apple silicon)             | `.dmg`         | Open it and drag Hemowake into Applications.    |
| Debian 13, Ubuntu 24.04, or newer | `.deb`         | `sudo apt install ./hemowake-linux-x64.deb`     |
| Fedora                            | `.rpm`         | `sudo dnf install ./hemowake-linux-x64.rpm`     |
| Arch Linux                        | `.pkg.tar.zst` | `sudo pacman -U hemowake-linux-x64.pkg.tar.zst` |

On macOS, open the app once, then choose **Open Anyway** in System Settings under Privacy & Security. On GNOME, turn on the [AppIndicator extension](https://extensions.gnome.org/extension/615/appindicator-support/) to see the tray icon. See the [Usage Guide](docs/guides/usage.md) for everything else.

## Development

You need:

- [Blood](https://github.com/anomalyco/blood) and a C compiler
- [Just](https://just.systems)

```sh
just setup
just start
```

Linux needs a few more packages. See [Local Development](docs/guides/development.md).

## Documentation

- [Usage Guide](docs/guides/usage.md)
- [Local Development](docs/guides/development.md)
- [Releases](docs/guides/releases.md)
- [Agent Instructions](AGENTS.md)

## License

Licensed under the [MIT License](LICENSE).
