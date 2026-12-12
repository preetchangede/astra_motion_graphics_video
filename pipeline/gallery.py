#!/usr/bin/env python3
"""Make the stills and a circular cut for the repository from the RGB negative."""

import argparse
from math import cos, pi
from pathlib import Path

from PIL import Image

STILLS = {
    "mineral": 162,
    "rupture": 187,
    "boule": 350,
    "wafers": 450,
    "lithography": 579,
    "contacts": 799,
    "routes": 850,
    "die": 976,
    "package": 1007,
    "accelerator": 1104,
    "corridor": 1215,
    "matrix": 1315,
    "knot": 1393,
    "learning": 1460,
    "iris": 1565,
}

# Frames in the teaser are chosen separately from the actual 30 Hz edit.
# The end of the teaser returns to the quartz reflected in the cornea.
MONTAGE = [
    *range(154, 175),
    175,
    177,
    180,
    183,
    187,
    193,
    202,
    215,
    234,
    254,
    267,
    276,
    283,
    *range(291, 368, 6),
    *range(391, 470, 4),
    *range(554, 606, 7),
    *range(774, 852, 6),
    *range(951, 1036, 6),
    *range(1052, 1118, 4),
    *range(1205, 1255, 6),
    1259,
    1264,
    1267,
    1270,
    1275,
    1283,
    1293,
    1302,
    1311,
    1318,
    1330,
    1342,
    *range(1349, 1413, 5),
    *range(1450, 1529, 5),
    *range(1532, 1558, 3),
    *range(1558, 1569),
]


def frame(negative, i):
    return Image.frombytes("RGB", (1920, 1080), (negative / f"{i:04d}.rgb").read_bytes())


def gallery(negative, docs):
    out = docs / "stills"
    out.mkdir(parents=True, exist_ok=True)
    for name, i in STILLS.items():
        frame(negative, i).save(out / (name + ".jpg"), quality=95, subsampling=0, optimize=True)


def montage(negative, docs, width):
    docs.mkdir(parents=True, exist_ok=True)
    height = width * 9 // 16
    output = docs / "preview.webp"
    frames = []
    for n, i in enumerate(MONTAGE):
        a = frame(negative, i)
        # Restrict the editorial crop to this loop. The film ends on type.
        f = max(0, min(1, 1 - (len(MONTAGE) - 4 - n) / 13))
        f = f * f * (3 - 2 * f)
        k = 0.5 / (1 + f * 2.22)
        box = (1920 * (0.5 - k), 1080 * (0.5 - k), 1920 * (0.5 + k), 1080 * (0.5 + k))
        thumb = a.resize((width, height), Image.Resampling.LANCZOS, box=box)
        # In the loop only, match the reflection back to the opening grain.
        to_loop = len(MONTAGE) - n
        if to_loop <= 4:
            anchor = frame(negative, 154 - to_loop).resize(thumb.size, Image.Resampling.LANCZOS)
            thumb = Image.blend(thumb, anchor, (1 + cos(pi * (to_loop - 1) / 4)) * 0.5)
        frames.append(thumb)
    ms = [round(1000 * n / 15) for n in range(len(frames) + 1)]
    frames[0].save(
        output,
        save_all=True,
        append_images=frames[1:],
        duration=[b - a for a, b in zip(ms, ms[1:])],
        loop=0,
        quality=84,
        method=4,
    )
    with Image.open(output) as preview:
        assert preview.n_frames == len(MONTAGE)
        print(f"{output} · {preview.n_frames} frames · {output.stat().st_size:,} bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--negative", type=Path, default=Path("build/negative"))
    parser.add_argument("--docs", type=Path, default=Path("docs"))
    parser.add_argument("--width", type=int, default=800)
    parser.add_argument("--only", choices=["stills", "loop"])
    args = parser.parse_args()
    if args.only != "loop":
        gallery(args.negative, args.docs)
    if args.only != "stills":
        montage(args.negative, args.docs, args.width)
