#!/usr/bin/env python3
"""Read-only EC monitor (ec_sys, write_support off). Prints the registers
gtbook-cc uses plus temperatures once a second, and flags any byte in
0x30-0x5F that changed. Stop with Ctrl-C."""
import os, time

EC = "/sys/kernel/debug/ec/ec0/io"
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "ecwatch-log.txt")

def read():
    with open(EC, "rb") as f:
        return f.read(256)

prev = read()
with open(LOG, "w") as log:
    hdr = "time  0x40 0x41 0x4C 0x4D  CPU°C(0x56) GPU°C(0x58)  changed(0x30-0x5F)"
    print(hdr); log.write(hdr + "\n")
    try:
        while True:
            cur = read()
            changed = [f"{i:02X}:{prev[i]}->{cur[i]}" for i in range(0x30, 0x60)
                       if cur[i] != prev[i] and i not in (0x56, 0x57, 0x58)]
            line = (f"{time.strftime('%H:%M:%S')} {cur[0x40]:4} {cur[0x41]:4} "
                    f"{cur[0x4C]:4} {cur[0x4D]:4}  {cur[0x56]:11} {cur[0x58]:11}  "
                    + " ".join(changed))
            print(line); log.write(line + "\n"); log.flush()
            prev = cur
            time.sleep(1)
    except KeyboardInterrupt:
        print("\nstopped, log:", LOG)
