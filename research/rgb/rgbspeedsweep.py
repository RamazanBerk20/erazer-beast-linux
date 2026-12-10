#!/usr/bin/env python3
"""Filmed speed sweep: 'cycle' (0x14, whole keyboard shifts color) with one unused
byte changed per step. The color-loop period of each step is measured from video.
Sync marker: lights OFF for 4 s at start and end."""
import os, time, hid

HOLD = 12
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "rgbspeedsweep-log.txt")

def send(h, overrides):
    p = [0] * 64
    p[0] = 0x06
    for i, v in overrides.items():
        p[i] = v
    p[63] = sum(p[1:63]) & 0xFF
    h.write(p)

def cycle(byte=None, val=0):
    ov = {1: 0x14, 2: 0x04, 10: 254}
    if byte is not None:
        ov[byte] = val
    return ov

STEPS = [("baseline", cycle())]
for byte in (3, 4, 5, 6, 11, 12):
    for val in (1, 9):
        STEPS.append((f"byte{byte}={val}", cycle(byte, val)))
    if byte == 5:
        STEPS.append(("baseline", cycle()))
STEPS.append(("baseline", cycle()))

def banner(n, total, name):
    os.system("clear")
    print("\n" * 4 + f"        STEP {n:02d} / {total:02d}\n        {name.upper()}" + "\n" * 4)

def main():
    print(__doc__)
    print(f"{len(STEPS)} steps x {HOLD}s, about {len(STEPS) * HOLD // 60 + 1} minutes.")
    input("Start filming the keyboard (keep the phone still), then press Enter...")
    info = next(d for d in hid.enumerate(0x340E, 0x8002) if d["interface_number"] == 1)
    h = hid.device(); h.open_path(info["path"])
    t0 = time.time()
    with open(LOG, "w") as log:
        def mark(label):
            log.write(f"{time.time() - t0:7.2f}s  {label}\n"); log.flush()
        send(h, {1: 0x10, 2: 0x04}); mark("SYNC off"); banner(0, len(STEPS), "sync: lights off")
        time.sleep(4)
        for i, (name, ov) in enumerate(STEPS, 1):
            send(h, {1: 0x11, 2: 0x04}); time.sleep(0.3)
            send(h, ov)
            mark(f"step {i:02d} {name}")
            banner(i, len(STEPS), name)
            time.sleep(HOLD)
        send(h, {1: 0x10, 2: 0x04}); mark("SYNC off (end)"); banner(0, len(STEPS), "end: lights off")
        time.sleep(4)
        send(h, {1: 0x11, 2: 0x04}); time.sleep(0.3); send(h, cycle())
        mark("done, back to cycle")
    h.close()
    print(f"Done. Stop filming. Log: {LOG}")

if __name__ == "__main__":
    main()
