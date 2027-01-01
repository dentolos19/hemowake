# Run through scripts/publishing.py, which sets the variables. RPM finds the libraries in the binary by itself.
%global debug_package %{nil}
%global __os_install_post %{nil}

Name: hemowake
Version: %{getenv:VERSION}
Release: %{getenv:RELEASE}
Summary: Keep the computer awake, also with the lid closed
License: MIT
URL: https://github.com/dentolos19/hemowake
# The app only looks for this one after it started.
Requires: libvulkan.so.1()(64bit)
Recommends: (gnome-shell-extension-appindicator if gnome-shell)
Recommends: mesa-vulkan-drivers
Recommends: upower

%description
Hemowake stays in the tray with one switch, a timer, and a limit for the
battery.

%install
mkdir -p %{buildroot}
cp -a "$STAGE/." %{buildroot}

%files
%license /usr/share/licenses/hemowake/LICENSE
/usr/bin/hemowake
/usr/share/applications/hemowake.desktop
/usr/share/icons/hicolor/scalable/apps/hemowake.svg
/usr/share/metainfo/me.dennise.hemowake.metainfo.xml
