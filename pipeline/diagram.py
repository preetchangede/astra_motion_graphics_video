#!/usr/bin/env python3
"""Print a timing chart. Each horizontal pixel is one frame or 1,600 sample pairs."""

import subprocess as sp
from pathlib import Path

import numpy as np
from boards import board as sketch
from gallery import frame
from PIL import Image, ImageDraw, ImageFont, ImageOps
from scipy.io.wavfile import read

sections = [
    (0, "SAND", 162),
    (8, "SILICON", 451),
    (18, "ENGINEERING", 812),
    (30, "COMPUTE", 1104),
    (42, "INTELLIGENCE", 1559),
    (53, "REVEAL", 1688),
]
BG = "#06080a"
WHITE = "#edf2f5"
BLUE = "#a3bdcc"
WARM = "#ffb768"
RULE = "#2d393e"
font_path = Path("art/type")


def plot():
    scale = 2
    board = Image.new("RGB", (1920 * scale, 675 * scale), BG)
    draw = ImageDraw.Draw(board)

    def label(x, y, txt, size=21, ink=WHITE, right=False, title=False):
        name = "SpaceGrotesk.ttf" if title else "IBMPlexMono-Regular.ttf"
        f = ImageFont.truetype(str(font_path / name), size * scale)
        if title:
            f.set_variation_by_axes([570])
        draw.text((x * scale, y * scale), txt, anchor="rm" if right else "lm", font=f, fill=ink)

    def segment(x, y, x1, y1, color=RULE, width=1):
        draw.line((x * scale, y * scale, x1 * scale, y1 * scale), fill=color, width=width * scale)

    negative = Path("build/negative")
    for (start, name, f), end in zip(sections, [8, 18, 30, 42, 53, 60]):
        x = 60 + start * 30
        w = 30 * (end - start)
        label(x, 48, f"{start:02d}", 22, WARM)
        label(x + 43, 48, name, 22, WHITE, title=True)
        photo = frame(negative, f)
        tile = ImageOps.fit(photo, ((w - 3) * scale, 142 * scale), method=Image.Resampling.LANCZOS)
        board.paste(tile, ((x + 1) * scale, 80 * scale))
    # Twelve lanes ordered from the left to the right edge of the film.
    intensity, hot, cold = np.split(np.loadtxt("art/light.csv", delimiter=","), 3, axis=1)
    bright = (1 - np.exp(-intensity / 116)) ** 0.73
    amber = (1 - np.exp(-hot / 58)) ** 0.69
    ice = (1 - np.exp(-cold / 23)) ** 0.73
    pigment = (
        bright[..., None] * np.array([151, 163, 177])
        + amber[..., None] * np.array([186, 92, 19])
        + ice[..., None] * np.array([9, 98, 137])
    )
    pigment = np.clip(pigment + [4, 7, 10], 0, 255).astype("B")
    label(60, 268, "LIGHT", 23, title=True)
    label(1860, 268, "12 VERTICAL STRIPS", 20, BLUE, right=True)
    for row, band in enumerate(pigment.transpose(1, 0, 2)):
        y = 299 + row * 10
        board.paste(Image.new("RGB", (1800 * scale, 9 * scale), "#0c1114"), (60 * scale, y * scale))
        tile = Image.fromarray(band[None, :, :]).resize((1590 * scale, 9 * scale), Image.Resampling.NEAREST)
        board.paste(tile, (60 * scale, y * scale))
    label(60, 462, "SOUND", 23, title=True)
    label(1860, 462, "L + R     /     48 kHz", 20, BLUE, right=True)
    # Draw peak and RMS at full scale on either side of the stereo centre.
    rate, audio = read("build/score.wav")
    assert rate == 48000 and audio.shape == (2880000, 2)
    audio = audio.astype("d").reshape((1800, 1600, 2)) / (2**31)
    peak = abs(audio).max(axis=1)
    rms = (audio**2).mean(axis=1) ** 0.5
    y0 = 542
    for i, (p, r) in enumerate(zip(peak, rms)):
        if not p.any():
            continue
        x = 60 + i
        segment(x, y0 - p[0] * 78, x, y0 + p[1] * 78, "#446170")
        segment(x, y0 - r[0] * 78, x, y0 + r[1] * 78, WHITE)
    segment(60, y0, 1860, y0, "#809ca5")
    for i in range(61):
        x = 60 + i * 30
        segment(x, 614, x, 622 if i % 5 == 0 else 617, BLUE if i % 5 == 0 else RULE)
    for i in [0, 8, 18, 30, 42, 53, 60]:
        x = 60 + i * 30
        ink = WARM if i == 53 else "#5c717a"
        for y1, y2 in [(294, 423), (481, 621)]:
            segment(x, y1, x, y2, ink)
        label(x, 643, f"{i:02d} s", 20, WARM if i == 53 else BLUE, right=i == 60)
    out = Path("docs/score.png")
    board.resize((1920, 675), Image.Resampling.LANCZOS).save(out, optimize=True)
    print(out)


def development():
    """Recreate the relevant animatic and shutter tests from code."""
    negative = Path("build/negative")
    # Every pair samples an identical frame of the guide and final picture.
    proof = Image.new("RGB", (1920, 550), BG)
    for col, number in enumerate((162, 450, 1215, 1558)):
        for row, picture in enumerate((sketch(number), frame(negative, number))):
            proof.paste(
                picture.resize((476, 268), Image.Resampling.LANCZOS), (2 + 480 * col, 4 + row * 274)
            )
    proof.save("docs/boards.jpg", quality=94, subsampling=0, optimize=True)
    # Recreate the first shutter from the original test settings. Only the
    # final 26-sample frame is needed in the release negative.
    raw = sp.check_output(["build/film", "1920", "1267", "1268", "1", "4", "0.46"])
    before = Image.frombytes("RGB", (1920, 1080), raw)
    after = frame(negative, 1267)
    detail = Image.new("RGB", (1336, 375), BG)
    for side, pic in enumerate((before, after)):
        detail.paste(pic.crop((400, 182, 1066, 557)), (670 * side, 0))
    detail.save("docs/shutter.png", optimize=True)


if __name__ == "__main__":
    plot()
    development()
