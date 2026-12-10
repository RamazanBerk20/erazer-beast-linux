#!/usr/bin/env python3
"""Third BYD N16 probe: find where static (0x12) takes its color and brightness."""
import os, time, hid

LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "rgbtest3-results.txt")

def open_dev():
    info = next(d for d in hid.enumerate(0x340E, 0x8002) if d["interface_number"] == 1)
    h = hid.device(); h.open_path(info["path"]); return h

def send(h, overrides):
    p = [0] * 64
    p[0] = 0x06
    for i, v in overrides.items():
        p[i] = v
    p[63] = sum(p[1:63]) & 0xFF
    h.write(p)

def static(**extra):  # static (0x12) at full brightness, plus one changed byte
    ov = {1: 0x12, 2: 0x04, 10: 254}
    ov.update({int(k[1:]): v for k, v in extra.items()})
    return ov

TESTS = [
    ("A static, plain",                 static()),
    ("B static, brightness ~25%",       static(b10=64)),
    ("C static, byte3=1",               static(b3=1)),
    ("D static, byte3=2",               static(b3=2)),
    ("E static, byte4=1",               static(b4=1)),
    ("F static, byte4=2",               static(b4=2)),
    ("G static, byte5=1",               static(b5=1)),
    ("H static, byte5=2",               static(b5=2)),
    ("I static, byte6=1",               static(b6=1)),
    ("J static, byte6=2",               static(b6=2)),
    ("K static, byte11=1",              static(b11=1)),
    ("L static, red in bytes 3-5",      static(b3=255, b4=0, b5=0)),
    ("M static, red in bytes 11-13",    static(b11=255, b12=0, b13=0)),
]

def main():
    h = open_dev()
    print("Each test sets a STATIC light. Type the color you see and whether")
    print("it is bright or dim (e.g. 'green bright', 'red', 'blue dim', 'off').\n")
    with open(LOG, "w") as log:
        for name, ov in TESTS:
            send(h, {1: 0x11, 2: 0x04})      # lights on first
            time.sleep(0.7)
            send(h, ov)
            ans = input(f"{name}: ").strip()
            log.write(f"{name} -> {ans}\n"); log.flush()
    h.close()
    print(f"\nDone. Results: {LOG}")

if __name__ == "__main__":
    main()
