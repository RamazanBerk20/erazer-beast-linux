#!/usr/bin/env python3
"""Look for an animation-speed byte: run 'flow' (0x15) with one unused byte changed
and compare its speed with the plain baseline."""
import os, time, hid

LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "rgbspeed-results.txt")

def send(h, overrides):
    p = [0] * 64
    p[0] = 0x06
    for i, v in overrides.items():
        p[i] = v
    p[63] = sum(p[1:63]) & 0xFF
    h.write(p)

def flow(**extra):
    ov = {1: 0x15, 2: 0x04, 10: 254}
    ov.update({int(k[1:]): v for k, v in extra.items()})
    return ov

TESTS = [("A baseline flow", flow())]
for byte in (3, 4, 5, 6, 11, 12):
    for val in (1, 5):
        TESTS.append((f"byte{byte}={val}", flow(**{f"b{byte}": val})))

info = next(d for d in hid.enumerate(0x340E, 0x8002) if d["interface_number"] == 1)
h = hid.device(); h.open_path(info["path"])
print("Test A is the normal speed. For every other test, compare with A and type")
print("'faster', 'slower', 'same', or describe anything else. Enter repeats nothing,")
print("so take a few seconds to watch before answering.\n")
with open(LOG, "w") as log:
    for name, ov in TESTS:
        send(h, {1: 0x11, 2: 0x04}); time.sleep(0.3)
        send(h, ov)
        ans = input(f"{name}: ").strip()
        log.write(f"{name} -> {ans}\n"); log.flush()
send(h, {1: 0x11, 2: 0x04}); time.sleep(0.3); send(h, flow())
h.close()
print(f"\nDone (left on normal flow). Results: {LOG}")
