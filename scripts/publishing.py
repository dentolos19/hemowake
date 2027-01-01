# /// script
# requires-python = ">=3.13"
# dependencies = []
# ///
"""Installs the built app for the current user, or packages it for others into `dist/`."""

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HOME = Path.home()
DIST = Path("dist")
LINUX = Path("packaging/linux")
# A new library in the Linux build has to be added here and to `PKGBUILD`. RPM finds it by itself.
DEBIAN_CONTROL = """\
Package: hemowake
Version: {version}-{release}
Architecture: amd64
Maintainer: dentolos19 <dentolos19@users.noreply.github.com>
Section: utils
Priority: optional
Homepage: https://github.com/dentolos19/hemowake
Depends: libc6 (>= 2.38), libdbus-1-3, libfontconfig1, libfreetype6, libgcc-s1, libharfbuzz0b, libvulkan1, \
libwayland-client0, libxcb-randr0, libxcb1, libxkbcommon0
Recommends: mesa-vulkan-drivers, upower
Suggests: gnome-shell-extension-appindicator
Description: Keep the computer awake, also with the lid closed
 Hemowake stays in the tray with one switch, a timer, and a limit for the
 battery.
"""


def install_macos() -> None:
    app = Path("/Applications/Hemowake.app")
    bundle(app)
    link = HOME / ".local/bin/hemowake"
    link.parent.mkdir(parents=True, exist_ok=True)
    link.unlink(missing_ok=True)
    link.symlink_to(app / "Contents/MacOS/hemowake")


def install_linux() -> None:
    share = HOME / ".local/share"
    place("hemowake", HOME / ".local/bin/hemowake", 0o755)
    place(LINUX / "hemowake.desktop", share / "applications/hemowake.desktop")
    place("icon.svg", share / "icons/hicolor/scalable/apps/hemowake.svg")
    # Desktops trust an older index of the icons in this folder, and miss the new one, unless the folder is newer.
    (share / "icons/hicolor").touch()


def package_macos() -> None:
    app = Path(".tmp/Hemowake.app")
    bundle(app)
    run("ditto", "-c", "-k", "--keepParent", app, DIST / "hemowake-macos-arm64.zip")
    # The user drags the app into Applications inside the disk image.
    with tempfile.TemporaryDirectory() as temp:
        run("ditto", app, Path(temp, app.name))
        Path(temp, "Applications").symlink_to("/Applications")
        image = DIST / "hemowake-macos-arm64.dmg"
        run("hdiutil", "create", "-volname", "Hemowake", "-srcfolder", temp, "-format", "UDZO", "-ov", image)


def package_linux() -> None:
    version = re.search(r'^ *version: "(.*)"$', Path("package.blood").read_text(), re.MULTILINE)
    if not version:
        sys.exit("package.blood has no version.")
    # Lets package managers see that a preview build is newer when the version is the same.
    release = os.environ.get("GITHUB_RUN_NUMBER", "1")
    run("tar", "-czf", DIST / "hemowake-linux-x64.tar.gz", "hemowake")

    # Some systems let the group write to new folders, which would end up in the packages.
    os.umask(0o022)
    with tempfile.TemporaryDirectory() as temp:
        stage = Path(temp, "stage")
        place("hemowake", stage / "usr/bin/hemowake", 0o755)
        place(LINUX / "hemowake.desktop", stage / "usr/share/applications/hemowake.desktop")
        metadata = "me.dennise.hemowake.metainfo.xml"
        place(LINUX / metadata, stage / "usr/share/metainfo" / metadata)
        place("icon.svg", stage / "usr/share/icons/hicolor/scalable/apps/hemowake.svg")
        license = stage / "usr/share/licenses/hemowake/LICENSE"
        place("LICENSE", license)
        variables = os.environ | {"VERSION": version[1], "RELEASE": release, "STAGE": str(stage)}

        # Fedora and other systems with RPM.
        rpm = ["rpmbuild", "-bb", "--target", "x86_64", "--define", f"_topdir {temp}/rpm", LINUX / "hemowake.spec"]
        run(*rpm, env=variables)
        collect(Path(temp, "rpm/RPMS/x86_64"), "hemowake-*.rpm", "hemowake-linux-x64.rpm")

        # Arch Linux. Ubuntu has `makepkg` too, which refuses to run as root.
        shutil.copy(LINUX / "PKGBUILD", temp)
        arch = {"CARCH": "x86_64", "PKGEXT": ".pkg.tar.zst"}
        run("makepkg", "--nodeps", cwd=temp, env=variables | arch)
        collect(Path(temp), "hemowake-*.pkg.tar.zst", "hemowake-linux-x64.pkg.tar.zst")

        # Debian and Ubuntu, which keep the license somewhere else.
        place("LICENSE", stage / "usr/share/doc/hemowake/copyright")
        shutil.rmtree(stage / "usr/share/licenses")
        (stage / "DEBIAN").mkdir()
        (stage / "DEBIAN/control").write_text(DEBIAN_CONTROL.format(version=version[1], release=release))
        run("dpkg-deb", "--build", "--root-owner-group", stage, DIST / "hemowake-linux-x64.deb")


def bundle(app: Path) -> None:
    """Puts the macOS app at the path `app`, signed without a certificate, because it needs no permission that one would keep."""
    place("packaging/macos/Info.plist", app / "Contents/Info.plist")
    place("packaging/macos/icon.icns", app / "Contents/Resources/icon.icns")
    place("hemowake", app / "Contents/MacOS/hemowake", 0o755)
    run("codesign", "--force", "--sign", "-", app)


def place(source: str | Path, target: Path, mode: int = 0o644) -> None:
    target.parent.mkdir(parents=True, exist_ok=True)
    # A new file instead of new content keeps a running app working, and macOS from checking it against an old signature.
    target.unlink(missing_ok=True)
    shutil.copyfile(source, target)
    target.chmod(mode)


def collect(folder: Path, pattern: str, name: str) -> None:
    [file] = folder.glob(pattern)
    shutil.copyfile(file, DIST / name)


def run(*command: str | Path, **options) -> None:
    result = subprocess.run(command, check=False, **options)
    if result.returncode != 0:
        sys.exit(f"`{command[0]}` failed.")


RECIPES = {
    ("install", "darwin"): install_macos,
    ("install", "linux"): install_linux,
    ("package", "darwin"): package_macos,
    ("package", "linux"): package_linux,
}

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("recipe", choices=["install", "package"])
options = parser.parse_args()

recipe = RECIPES.get((options.recipe, sys.platform))
if not recipe:
    sys.exit("Hemowake only runs on macOS and Linux.")
if options.recipe == "package":
    DIST.mkdir(exist_ok=True)
recipe()
