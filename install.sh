#!/bin/sh
# Install the `erazer` command (keyboard lighting) for the current user.
# Creates ~/.local/bin/erazer -> erazer-kbd.py in this repo, so `git pull` updates it.
# Optional: `sudo ./install.sh --udev` also installs the udev rule for the RGB controller.
set -e
here="$(cd "$(dirname "$0")" && pwd)"

if [ "$1" = "--udev" ]; then
    install -m 0644 "$here/udev/99-erazer-kbd.rules" /etc/udev/rules.d/99-erazer-kbd.rules
    udevadm control --reload-rules
    udevadm trigger --subsystem-match=hidraw
    echo "udev rule installed."
    exit 0
fi

python3 -c "import hid" 2>/dev/null || {
    echo "Python 'hid' module missing. Arch/CachyOS: sudo pacman -S python-hidapi" >&2
    exit 1
}

mkdir -p "$HOME/.local/bin"
chmod +x "$here/erazer-kbd.py"
ln -sf "$here/erazer-kbd.py" "$HOME/.local/bin/erazer"
echo "Installed: $HOME/.local/bin/erazer -> $here/erazer-kbd.py"
case ":$PATH:" in
    *":$HOME/.local/bin:"*) ;;
    *) echo "Note: add ~/.local/bin to your PATH." ;;
esac
echo "Try: erazer ripple 80"
