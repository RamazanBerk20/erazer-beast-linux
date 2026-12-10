#!/usr/bin/env python3
"""Measure the color-loop time of each step in a video of rgbspeedsweep.py.

Usage: measure_speed.py VIDEO SYNC_OFFSET_S CROP
  SYNC_OFFSET_S  video time (s) at which the first 'SYNC off' happened
  CROP           ffmpeg crop of the keyboard, e.g. 2000:680:1040:1440

The video is tone-mapped (phones record HLG HDR), shrunk, and averaged per
frame. Ambient light is taken from the lights-off sync and subtracted, then the
total hue travel within each step gives the loop time.
"""
import colorsys, os, subprocess, sys
import numpy as np

video, offset, crop = sys.argv[1], float(sys.argv[2]), sys.argv[3]
FPS, W, H = 10, 50, 18
here = os.path.dirname(os.path.abspath(__file__))
vf = (f"fps={FPS},crop={crop},scale={W}:{H},zscale=t=linear:npl=100,format=gbrpf32le,"
      "zscale=p=bt709,tonemap=hable:desat=0,zscale=t=bt709:m=bt709:r=tv,format=rgb24")
raw = subprocess.run(["ffmpeg", "-v", "error", "-i", video, "-vf", vf, "-f", "rawvideo", "-"],
                     check=True, capture_output=True).stdout
m = np.frombuffer(raw, np.uint8).reshape(-1, H, W, 3).astype(float).reshape(-1, H * W, 3).mean(1)

amb = m[int((offset + 0.5) * FPS):int((offset + 3.5) * FPS)].mean(0)
led = np.clip(m - amb, 0, None)
hue = np.array([colorsys.rgb_to_hsv(*(c / (c.max() + 1e-6)))[0] * 360 for c in led])

log = open(os.path.join(here, "rgbspeedsweep-log.txt")).read().splitlines()
steps = [(float(l.split("s")[0]), l.split(None, 3)[-1]) for l in log if " step " in l]
for t, name in steps:
    a, b = int((t + offset + 1.0) * FPS), int((t + offset + 11.8) * FPS)
    d = (np.diff(hue[a:b]) + 180) % 360 - 180
    print(f"{name:12} hue travel {d.sum():5.0f} deg in 10.8 s -> loop {360 * 10.8 / abs(d.sum()):5.1f} s")
