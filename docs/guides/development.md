# Local Development

## System Requirements

- **macOS**: Nothing more, and no permission
- **Linux, Running**: systemd or elogind, and UPower for the battery
- **Linux, Tray**: On GNOME, the AppIndicator extension
- **Linux, Building**: Clang 19 or newer, a Vulkan driver, [`wgpu-native`](https://github.com/gfx-rs/wgpu-native) 29 in `/usr/local`, and the development packages in [`action.yml`](../../.github/actions/setup/action.yml). It does not build without the one for D-Bus, and cannot open a window without the others

## Building

Build a standalone `hemowake` binary.

```sh
just build
```

## Starting in the Tray

The system runs this at sign-in. It shows no window unless there is no tray after ten seconds.

```sh
./hemowake tray
```

## Checking What It Holds

On macOS, the first command lists what keeps the Mac awake, and the second shows each change of the lid. The lid is held after `0->2` and let go after `2->0`.

```sh
pmset -g assertions
/usr/bin/log show --last 5m --predicate 'eventMessage CONTAINS "setClamShellSleepDisable"'
```

On Linux, `systemd-inhibit --list` shows it.

## Packaging

Build the installers and the archive for the system you are on into `dist/`.

```sh
just package
```

It needs [uv](https://docs.astral.sh/uv). Linux also needs `dpkg-deb`, `rpmbuild`, `makepkg`, and `bsdtar`, which the [app build](../../.github/workflows/build.yml) installs on Ubuntu.

## Installation

Build the app and install it for the current user, which needs [uv](https://docs.astral.sh/uv). To update, quit Hemowake and run it again.

```sh
just install
```

The `hemowake` command goes to `~/.local/bin`, and on macOS the app goes to `/Applications`.
