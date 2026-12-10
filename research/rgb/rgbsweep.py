#!/usr/bin/env python3
"""Filmed sweep of BYD N16 (340e:8002) lighting states.
Each step holds HOLD seconds. Step start times are logged so video frames can
be matched to commands. Sync marker: lights OFF for 4 s at start and end."""
import os, time, hid

HOLD = 6
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "rgbsweep-log.txt")

def open_dev():
    info = next(d for d in hid.enumerate(0x340E, 0x8002) if d["interface_number"] == 1)
    h = hid.device(); h.open_path(info["path"]); return h

def send(h, cmd, br=254):
    p = [0] * 64
    p[0], p[1], p[2], p[10] = 0x06, cmd, 0x04, br
    p[63] = sum(p[1:63]) & 0xFF
    h.write(p)

KNOWN = [
    ("on",                 [0x11]),
    ("static",             [0x12]),
    ("static again",       [0x12]),
    ("static again",       [0x12]),
    ("static again",       [0x12]),
    ("breath",             [0x13]),
    ("breath again",       [0x13]),
    ("cycle",              [0x14]),
    ("cycle again",        [0x14]),
    ("flow",               [0x15]),
    ("flow again",         [0x15]),
    ("wave",               [0x16]),
    ("wave again",         [0x16]),
    ("wave again",         [0x16]),
]
UNKNOWN = [(f"unknown 0x{c:02X}", [c]) for c in range(0x17, 0x20)]

def banner(n, total, name, cmd):
    os.system("clear")
    print("\n" * 4)
    print(f"        STEP {n:02d} / {total:02d}")
    print(f"        {name.upper()}   (0x{cmd:02X})")
    print("\n" * 4)

def main():
    print(__doc__)
    extra = input("Also try the unknown codes 0x17-0x1F? They are next to the known\n"
                  "effect codes, but untested on this keyboard. [y/N]: ").strip().lower() == "y"
    steps = KNOWN + (UNKNOWN if extra else [])
    input("\nStart filming the keyboard (and this screen if you can), then press Enter...")
    h = open_dev()
    t0 = time.time()
    with open(LOG, "w") as log:
        def mark(label):
            line = f"{time.time() - t0:7.2f}s  {label}"
            log.write(line + "\n"); log.flush()
        send(h, 0x10); mark("SYNC off"); banner(0, len(steps), "sync: lights off", 0x10)
        time.sleep(4)
        send(h, 0x11); time.sleep(0.3)
        for i, (name, cmds) in enumerate(steps, 1):
            for c in cmds:
                send(h, c)
            mark(f"step {i:02d} {name} 0x{cmds[-1]:02X}")
            banner(i, len(steps), name, cmds[-1])
            time.sleep(HOLD)
        send(h, 0x10); mark("SYNC off (end)"); banner(0, len(steps), "end: lights off", 0x10)
        time.sleep(4)
        send(h, 0x11); time.sleep(0.3); send(h, 0x14)
        mark("done, back to cycle")
    h.close()
    print(f"Done. Stop filming. Log: {LOG}")

if __name__ == "__main__":
    main()
