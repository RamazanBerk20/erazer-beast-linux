#!/usr/bin/env python3
"""Filmed speed sweep, round 3: bytes [7..9] (ignored as color) on cycle.\nRound 2 notes follow. Hypothesis: [2] is the payload length (4 by
default), so bytes past [10] were ignored in round 1. Each step raises [2] and
fills candidate bytes. Runs on 'cycle' (0x14) and 'breath' (0x13).
Red is kept in [7..9] in every step, so a working color field would show too.
Sync marker: lights OFF for 4 s at start and end."""
import os, time, hid

HOLD = 11
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "rgbspeedsweep3-log.txt")

def send(h, overrides):
    p = [0] * 64
    p[0] = 0x06
    for i, v in overrides.items():
        p[i] = v
    p[63] = sum(p[1:63]) & 0xFF
    h.write(p)

def cycle(r=0, g=0, b=0):
    return {1: 0x14, 2: 0x04, 7: r, 8: g, 9: b, 10: 254}

STEPS = [("cycle baseline 0,0,0", cycle())]
for idx, label in ((7, "b7"), (8, "b8"), (9, "b9")):
    for val in (1, 9, 255):
        rgb = [0, 0, 0]; rgb[idx - 7] = val
        STEPS.append((f"cycle {label}={val}", cycle(*rgb)))
    STEPS.append(("cycle baseline 0,0,0", cycle()))

def banner(n, total, name):
    os.system("clear")
    print("\n" * 4 + f"        STEP {n:02d} / {total:02d}\n        {name.upper()}" + "\n" * 4)

def main():
    print(__doc__)
    print(f"{len(STEPS)} steps x {HOLD}s, about {len(STEPS) * HOLD // 60 + 1} minutes.")
    input("Put the phone where it was last time (keep it still), start filming, then press Enter...")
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
        send(h, {1: 0x11, 2: 0x04}); time.sleep(0.3); send(h, {1: 0x14, 2: 0x04, 10: 254})
        mark("done, back to cycle")
    h.close()
    print(f"Done. Stop filming. Log: {LOG}")

if __name__ == "__main__":
    main()
