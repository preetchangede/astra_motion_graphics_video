#!/usr/bin/env python3
"""Rasterize supersampled, kerned type. Everything else lives in the film clock."""

import struct
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

root = Path("art/type")
oversample = 4
lines = [
    ("Hello, world.", "IBMPlexMono-Regular.ttf", 58, None, -0.46),
    ("WE TAUGHT ROCKS TO THINK.", "SpaceGrotesk.ttf", 86, 572, 7.2),
]
Path("build").mkdir(exist_ok=True)
with open("build/type.bin", "wb") as file:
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
