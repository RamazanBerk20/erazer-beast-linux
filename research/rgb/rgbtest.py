#!/usr/bin/env python3
"""Interactive BYD N16 (340e:8002) protocol probe for the Erazer Beast 18 X1.
Sends one command variant at a time, asks what the keyboard shows, logs answers."""
import os, time, hid

LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "rgbtest-results.txt")
RED = (255, 0, 0)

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

def std(cmd, rgb=RED, br=254, b2=0x04):
    return {1: cmd, 2: b2, 7: rgb[0], 8: rgb[1], 9: rgb[2], 10: br}

TESTS = [
    ("A static red (0x11)",            std(0x11)),
    ("B breath red (0x12)",            std(0x12)),
    ("C clock red (0x13)",             std(0x13)),
    ("D rainbow (0x14)",               std(0x14, (255, 255, 255))),
    ("E flow (0x15)",                  std(0x15, (255, 255, 255))),
    ("F wave red (0x16)",              std(0x16)),
    ("G static red, byte2=0x00",       std(0x11, b2=0x00)),
    ("H static red, byte2=0x01",       std(0x11, b2=0x01)),
    ("I static red, color at 3-5",     {1: 0x11, 2: 0x04, 3: 255, 4: 0, 5: 0, 6: 254}),
    ("J zone1 static red (0x60)",      std(0x60)),
    ("K static blue (0x11)",           std(0x11, (0, 0, 255))),
]

def main():
    h = open_dev()
    print("For each test: look at the keyboard and type what you see")
    print("(e.g. 'red steady', 'green wave', 'off', 'no change'), then Enter.\n")
    with open(LOG, "w") as log:
        for name, ov in TESTS:
            send(h, {1: 0x10, 2: 0x04})      # off first, as a reset
            time.sleep(0.7)
            send(h, ov)
            ans = input(f"{name}: ").strip()
            log.write(f"{name} -> {ans}\n"); log.flush()
    send(h, {1: 0x10, 2: 0x04})
    h.close()
    print(f"\nDone, keyboard turned off. Results saved to {LOG}")

if __name__ == "__main__":
    main()
