"""Select exposures for a cut, draw a contact sheet and preserve full-size stills."""

import argparse, os, subprocess
import numpy as np
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

p = argparse.ArgumentParser()
p.add_argument("times", type=float, nargs="*")
p.add_argument("-w", type=int, default=768)
p.add_argument("-c", type=int, default=3)
p.add_argument("-d", type=int, default=500)
p.add_argument("-s", type=int, default=1)
p.add_argument("-b", default="build/film")
p.add_argument("-o", default="look")
p.add_argument("--cache", default="")
p.add_argument("--step", type=float)
p.add_argument("--shutter", type=float, default=0.41)
o = p.parse_args()
os.environ.setdefault("OMP_NUM_THREADS", "4")
os.environ.setdefault("OMP_WAIT_POLICY", "PASSIVE")
if o.step:
    o.times = list(np.arange(*o.times, o.step))
w = o.w
h = w * 9 // 16
d = o.d
c = min(o.c, len(o.times))
r = int(d * 9 / 16)
board = Image.new("RGB", (d * c, ((len(o.times) + c - 1) // c) * (r + 18)), "#121823")
draw = ImageDraw.Draw(board)
font = ImageFont.truetype("art/type/IBMPlexMono-Regular.ttf", 12)
if not o.cache:
    shots = [int(t * 24) for t in o.times]
    args = [o.b, w, shots[0], 3744 if len(shots) > 1 else shots[0] + 1, 1, o.s, o.shutter] + shots[1:]
    player = subprocess.Popen(list(map(str, args)), stdout=subprocess.PIPE)
for i, t in enumerate(o.times):
    f = int(t * 24)
    if o.cache:
        data = (Path(o.cache) / f"{f:04d}.rgb").read_bytes()
    else:
        data = player.stdout.read(w * h * 3)
        assert len(data) == w * h * 3, f"Renderer stopped on frame {f}"
    im = Image.frombytes("RGB", (w, h), data)
    im.save(f"build/{o.o}-{f}.png", compress_level=1)
    x = (i % c) * d
    y = (i // c) * (r + 18)
    board.paste(im.resize((d, r), Image.Resampling.LANCZOS), (x, y))
    draw.text((x + 8, y + r + 1), f"{f:04d}    {f / 24:06.2f}", font=font, fill="#afc3df")
board.save(f"build/{o.o}.jpg", quality=93, subsampling=0)

if not o.cache:
    player.stdout.close()
    if player.wait():
        raise RuntimeError("Renderer failed")
