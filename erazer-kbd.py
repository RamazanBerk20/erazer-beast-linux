#!/usr/bin/env python3
"""Keyboard lighting for the Medion Erazer Beast 18 X1 (BYD N16, USB 340e:8002).

Effect codes were mapped by hand on this laptop; they are one step off from the
byd-n16-rgb tool. Color selection is not known yet (static/wave are green).

Usage: erazer EFFECT [BRIGHTNESS 0-100]
Effects: off, on, static, breath, cycle, flow, wave,
         twinkle, ripple, rain, reactive, gradient
"""
import sys, time, hid

EFFECTS = {
    "off":      0x10,  # lights off
    "on":       0x11,  # lights on, last effect
    "static":   0x12,  # steady green
    "breath":   0x13,  # breathing, new color each breath
    "cycle":    0x14,  # whole keyboard shifts red -> orange -> yellow ...
    "flow":     0x15,  # rainbow flowing across the keyboard
    "wave":     0x16,  # green wave
    "twinkle":  0x17,  # random keys light up in random colors
    "ripple":   0x18,  # key press sends a ripple outward (reactive)
    "rain":     0x19,  # green streaks moving across keys
    "reactive": 0x1A,  # pressed key lights up, new color each press, fades
    "gradient": 0x1B,  # rainbow gradient green -> blue -> purple
}

def send(h, cmd, brightness_byte=0):
    p = [0] * 64
    p[0], p[1], p[2], p[10] = 0x06, cmd, 0x04, brightness_byte
    p[63] = sum(p[1:63]) & 0xFF
    h.write(p)

def main():
    if len(sys.argv) < 2 or sys.argv[1] not in EFFECTS:
        print(__doc__.strip()); sys.exit(1)
    effect = sys.argv[1]
    pct = int(sys.argv[2]) if len(sys.argv) > 2 else 100
    if not 0 <= pct <= 100:
        sys.exit("Brightness must be 0-100")
    info = next((d for d in hid.enumerate(0x340E, 0x8002) if d["interface_number"] == 1), None)
    if info is None:
        sys.exit("Keyboard RGB controller (340e:8002, interface 1) not found")
    h = hid.device(); h.open_path(info["path"])
    try:
        if effect in ("off", "on"):
            send(h, EFFECTS[effect])
        else:
            send(h, EFFECTS["on"])          # effects only apply while lights are on
            time.sleep(0.3)
            send(h, EFFECTS[effect], min(int(pct * 2.55), 254))
    finally:
        h.close()
    print(f"{effect} @ {pct}%" if effect not in ("off", "on") else effect)

if __name__ == "__main__":
    main()
