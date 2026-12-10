#!/usr/bin/env python3
"""Second BYD N16 probe: turn lights ON (0x11) before each effect command."""
import os, time, hid

LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "rgbtest2-results.txt")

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

def std(cmd, rgb=(255, 255, 255), br=254):
    return {1: cmd, 2: 0x04, 7: rgb[0], 8: rgb[1], 9: rgb[2], 10: br}

def shifted(cmd, rgb, br=254):  # color one byte earlier (6,7,8), brightness at 9
    return {1: cmd, 2: 0x04, 6: rgb[0], 7: rgb[1], 8: rgb[2], 9: br}

TESTS = [
    ("A rainbow (0x14)",                 std(0x14)),
    ("B wave, sent GREEN (0x16)",        std(0x16, (0, 255, 0))),
    ("C wave, sent BLUE (0x16)",         std(0x16, (0, 0, 255))),
    ("D breath, sent RED (0x12)",        std(0x12, (255, 0, 0))),
    ("E breath, sent GREEN (0x12)",      std(0x12, (0, 255, 0))),
    ("F flow (0x15)",                    std(0x15)),
    ("G clock, sent RED (0x13)",         std(0x13, (255, 0, 0))),
    ("H static RED, shifted bytes",      shifted(0x11, (255, 0, 0))),
    ("I zone1 static RED (0x60)",        std(0x60, (255, 0, 0))),
    ("J breath RED, shifted bytes",      shifted(0x12, (255, 0, 0))),
]

def main():
    h = open_dev()
    print("For each test, type what the keyboard shows (effect + color,")
    print("e.g. 'blue breathing', 'rainbow', 'green wave', 'no change'), then Enter.\n")
    with open(LOG, "w") as log:
        for name, ov in TESTS:
            send(h, {1: 0x11, 2: 0x04})      # lights ON first
            time.sleep(0.7)
            send(h, ov)
            ans = input(f"{name}: ").strip()
            log.write(f"{name} -> {ans}\n"); log.flush()
    send(h, {1: 0x11, 2: 0x04}); time.sleep(0.5)
    send(h, std(0x14))                         # leave it on rainbow
    h.close()
    print(f"\nDone (left on rainbow if it works). Results: {LOG}")

if __name__ == "__main__":
    main()
