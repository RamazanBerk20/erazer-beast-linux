#!/bin/sh
# ./install.sh              build + install Erazer Control (app and the `erazer` command) into ~/.local
# sudo ./install.sh --udev  install the udev rule so your user can talk to the RGB controller
# ./install.sh --script     only install the Python `erazer` script (no compiler needed)
set -e
here="$(cd "$(dirname "$0")" && pwd)"
prefix="$HOME/.local"

case "$1" in
--udev)
    install -m 0644 "$here/udev/70-erazer-kbd.rules" /etc/udev/rules.d/70-erazer-kbd.rules
    rm -f /etc/udev/rules.d/99-erazer-kbd.rules   # old name, loaded too late to work
    udevadm control --reload-rules
    udevadm trigger --subsystem-match=hidraw
    echo "udev rule installed."
    ;;
--script)
    python3 -c "import hid" 2>/dev/null || {
        echo "Python 'hid' module missing. Arch/CachyOS: sudo pacman -S python-hidapi" >&2
        exit 1
    }
    mkdir -p "$prefix/bin"
    chmod +x "$here/tools/erazer-kbd.py"
    ln -sf "$here/tools/erazer-kbd.py" "$prefix/bin/erazer"
    echo "Installed: $prefix/bin/erazer -> $here/tools/erazer-kbd.py"
    ;;
""|--app)
    for tool in cmake c++ pkg-config; do
        command -v "$tool" >/dev/null || {
            echo "Missing $tool. Arch/CachyOS: sudo pacman -S --needed cmake gcc pkgconf qt6-base libxkbcommon" >&2
            exit 1
        }
    done
    gen=""
    command -v ninja >/dev/null && gen="-G Ninja"
    cmake -S "$here/app" -B "$here/app/build" $gen -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix"
    cmake --build "$here/app/build"
    rm -f "$prefix/bin/erazer" "$prefix/share/icons/hicolor/scalable/apps/erazer-control.svg"   # older script symlink / old icon
    cmake --install "$here/app/build"
    command -v update-desktop-database >/dev/null && update-desktop-database "$prefix/share/applications" 2>/dev/null || true
    command -v gtk-update-icon-cache >/dev/null && gtk-update-icon-cache -q -t "$prefix/share/icons/hicolor" 2>/dev/null || true
    echo "Installed Erazer Control ($prefix/bin/erazer-control, in your app menu) and the 'erazer' command."
    case ":$PATH:" in *":$prefix/bin:"*) ;; *) echo "Note: add $prefix/bin to your PATH." ;; esac
    echo "Try: erazer ripple 80"
    ;;
*)
    echo "usage: $0 [--udev | --script]" >&2
    exit 1
    ;;
esac
