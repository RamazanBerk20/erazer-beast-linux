#!/usr/bin/env python3
"""Keyboard lighting for the Medion Erazer Beast 18 X1 (BYD N16, USB 340e:8002).

Usage: erazer EFFECT [COLOR] [BRIGHTNESS 0-100]

Effects:
  off, on                      lights off / on with the last effect
  static   [COLOR]             one steady color
  breath   [COLOR]             breathing (without COLOR: a new color each breath)
  snake    [COLOR]             streaks moving across the keys
  cycle                        whole keyboard shifts through colors
  flow, wave                   moving rainbow / wave
  starlight                    random keys twinkle
  ripple, mark                 reactive: ripple from / glow on pressed keys
  radar                        rainbow gradient
  music                        audio-reactive (needs audio data from the host; mostly dark)

COLOR: a name (red, green, blue, white, yellow, orange, cyan, purple, pink),
       hex (ff8800 or #ff8800) or r,g,b (255,136,0)
Animation speed and direction are fixed in the firmware (the official app has no
working speed control either).

Examples: erazer static red 80 | erazer breath 00aaff | erazer ripple 60
"""
import sys, time, hid

# Report layout from Medion's Control Center (ControlCenter.Core TxBuf):
#  [0] report ID 6 | [1] (group << 4) | command | [2] flags | [6] pack seq
#  [7..10] R, G, B, brightness (0-255) | [63] checksum of [1..62]
GROUP_KEYBOARD = 1
EFFECTS = {
    "off": 0x0, "on": 0x1, "static": 0x2, "breath": 0x3, "cycle": 0x4,
    "flow": 0x5, "wave": 0x6, "starlight": 0x7, "ripple": 0x8, "snake": 0x9,
    "mark": 0xA, "radar": 0xB, "music": 0xC,
}
ALIASES = {"always": "static", "gradual": "cycle", "twinkle": "starlight",
           "rain": "snake", "reactive": "mark", "gradient": "radar"}
COLOR_EFFECTS = {"static", "breath", "snake"}   # effects the app sends a color for
FLAG_COLOR = 0x01   # [2] bit 0; bit 1 'direction' has no visible effect, bit 2 = selected keys
COLORS = {
    "red": (255, 0, 0), "green": (0, 255, 0), "blue": (0, 0, 255),
    "white": (255, 255, 255), "yellow": (255, 200, 0), "orange": (255, 80, 0),
    "cyan": (0, 255, 255), "purple": (160, 0, 255), "pink": (255, 0, 120),
}

def parse_color(s):
    s = s.lower().lstrip("#")
    if s in COLORS:
        return COLORS[s]
    if "," in s:
        rgb = tuple(int(x) for x in s.split(","))
        if len(rgb) == 3 and all(0 <= v <= 255 for v in rgb):
            return rgb
    elif len(s) == 6:
        try:
            return tuple(int(s[i:i + 2], 16) for i in (0, 2, 4))
        except ValueError:
            pass
    raise ValueError(f"unknown color '{s}'")

def packet(cmd, flags=0, rgb=(0, 0, 0), level=0):
    p = [0] * 64
    p[0], p[1], p[2], p[6] = 0x06, (GROUP_KEYBOARD << 4) | cmd, flags, 0x11
    p[7:11] = [*rgb, level]
    p[63] = sum(p[1:63]) & 0xFF
    return p

def usage(msg=None):
    if msg:
        print(f"erazer: {msg}\n", file=sys.stderr)
    print(__doc__.strip())
    sys.exit(1)

def main():
    args = sys.argv[1:]
    if not args or args[0] in ("-h", "--help"):
        usage()
    effect = ALIASES.get(args[0].lower(), args[0].lower())
    if effect not in EFFECTS:
        usage(f"unknown effect '{args[0]}'")
    color, pct = None, 100
    for a in args[1:]:
        if a.isdigit() and len(a) <= 3:          # brightness; 6-digit hex goes to color
            pct = int(a)
            if pct > 100:
                usage("brightness must be 0-100")
        else:
            try:
                color = parse_color(a)
            except ValueError as e:
                usage(str(e))
    if color is not None and effect not in COLOR_EFFECTS:
        print(f"note: '{effect}' picks its own colors; the color is ignored", file=sys.stderr)

    info = next((d for d in hid.enumerate(0x340E, 0x8002) if d["interface_number"] == 1), None)
    if info is None:
        sys.exit("Keyboard RGB controller (340e:8002, interface 1) not found")
    h = hid.device()
    try:
        h.open_path(info["path"])
    except OSError:
        sys.exit("No access to the RGB controller. Install the udev rule: sudo ./install.sh --udev")
    try:
        if effect in ("off", "on"):
            h.write(packet(EFFECTS[effect]))
        else:
            h.write(packet(EFFECTS["on"]))          # effects only apply while lights are on
            time.sleep(0.3)
            flags = FLAG_COLOR if color and effect in COLOR_EFFECTS else 0
            h.write(packet(EFFECTS[effect], flags, color or (0, 0, 0), min(int(pct * 2.55), 255)))
    finally:
        h.close()
    desc = effect if effect in ("off", "on") else f"{effect} @ {pct}%"
    if color and effect in COLOR_EFFECTS:
        desc += " color #%02x%02x%02x" % color
    print(desc)

if __name__ == "__main__":
    main()
