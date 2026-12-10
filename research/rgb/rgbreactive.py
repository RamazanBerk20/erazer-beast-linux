#!/usr/bin/env python3
"""Check whether the 'dark' BYD N16 codes are reactive (light up on key press)."""
import os, time, hid

LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "rgbreactive-results.txt")
CODES = [0x18, 0x1A, 0x1C, 0x1D, 0x1E, 0x1F]

def send(h, cmd, br=254):
    p = [0] * 64
    p[0], p[1], p[2], p[10] = 0x06, cmd, 0x04, br
    p[63] = sum(p[1:63]) & 0xFF
    h.write(p)

info = next(d for d in hid.enumerate(0x340E, 0x8002) if d["interface_number"] == 1)
h = hid.device(); h.open_path(info["path"])
print("For each code: type some keys (anything), watch the keyboard,")
print("then write what you saw, e.g. 'keys light up red and fade', 'ripple', 'nothing'.\n")
with open(LOG, "w") as log:
    for c in CODES:
        send(h, 0x11); time.sleep(0.3); send(h, c)
        input(f"0x{c:02X} set. Type a few keys here, then press Enter: ")
        ans = input(f"0x{c:02X}  what happened? ").strip()
        log.write(f"0x{c:02X} -> {ans}\n"); log.flush()
send(h, 0x11); time.sleep(0.3); send(h, 0x14)
h.close()
print(f"\nDone, back to color cycle. Results: {LOG}")
