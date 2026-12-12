#!/usr/bin/env python3
"""Rasterize supersampled, kerned type. Everything else lives in the film clock."""

import struct
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

root = Path("art/type")
oversample = 4
sans = "SpaceGrotesk.ttf"
mono = "IBMPlexMono-Regular.ttf"
lines = [
    ("Hello, world.", mono, 56, None, -0.5),
    ("Hello, Earth.", mono, 56, None, -0.5),
    ("WE GAVE THE SKY A MIND.", sans, 84, 543, 8.3),
    ("2,500 m²", sans, 62, 475, 0),
    ("1 MW    /    PEAK", mono, 21, None, 1),
    ("30% CELLS   ·   NORMAL INCIDENCE", mono, 18, None, 1),
    ("600 km", sans, 53, 486, 0),
    ("ALTITUDE", mono, 18, None, 1.6),
    ("96.5 min", sans, 53, 486, 0),
    ("PER ORBIT", mono, 18, None, 1.6),
    ("35.4 min", sans, 53, 486, 0),
    ("IN SHADOW", mono, 18, None, 1.1),
    ("320 K", sans, 52, 462, 0.4),
    ("RADIATOR SURFACE", mono, 18, None, 1.6),
    ("1,870 m²", sans, 52, 462, 0.2),
    ("EMITTING AREA   /   IDEAL", mono, 18, None, 1),
    ("0", mono, 116, None, 0),
    ("1", mono, 116, None, 0),
    ("VISIBLE", mono, 18, None, 2),
    ("THERMAL", mono, 18, None, 2),
    ("HEAT ANOMALY", mono, 19, None, 1.3),
    ("51° 12' N    121° 44' W", mono, 23, None, 0.3),
    ("1,000 km²", sans, 48, 455, 0.2),
    ("FIELD OF VIEW", mono, 18, None, 1.4),
    ("0", mono, 29, None, 0),
    ("1", mono, 29, None, 0),
    ("1 MW   /   90% EMISSIVITY", mono, 18, None, 1),
    ("590 kWh", sans, 52, 465, 0),
    ("ECLIPSE RESERVE   /   1 MW", mono, 18, None, 1),
    ("FIREFLY", sans, 86, 590, 12),
    ("ORBITAL COMPUTE    /    01", mono, 20, None, 1.2),
]
Path("build").mkdir(exist_ok=True)
with open("build/type.bin", "wb") as file:
    file.write(struct.pack("<i", len(lines)))
    for text, name, size, weight, spacing in lines:
        f = ImageFont.truetype(str(root / name), size * oversample)
        if weight is not None:
            f.set_variation_by_axes([weight])
        width = f.getlength(text) / oversample + (len(text) - 1) * spacing
        # Align the ink rather than the bounding box of the em square.
        cap = -f.getbbox("H", anchor="ls")[1] / oversample
        file.write(struct.pack("<iff", len(text), width, cap))
        for i, c in enumerate(text):
            kern = f.getlength(text[: i + 1]) - f.getlength(c)
            x = kern / oversample + spacing * i - width * 0.5
            advance = f.getlength(c) / oversample + spacing
            left, top, r, b = f.getbbox(c, anchor="ls")
            mask = Image.new("L", (r - left + 12, b - top + 12))
            ImageDraw.Draw(mask).text((6 - left, 6 - top), c, font=f, fill=255, anchor="ls")
            file.write(
                struct.pack(
                    "<iifff", *mask.size, x + (left - 6) / oversample, (top - 6) / oversample, x + advance
                )
            )
            file.write(mask.tobytes())
        print(f"{name}     {width:.1f} px, cap height {cap:.1f} px")
