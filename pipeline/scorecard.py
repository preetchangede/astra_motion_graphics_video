"""Draw the film and eleven original stereo buses against a common sample clock."""

from argparse import ArgumentParser
from pathlib import Path

import numpy as np
import soundfile as sf
from PIL import Image, ImageColor, ImageDraw, ImageFont

LEFT, W, H = 282, 1872, 1208
BANDS = [
    ("voice", "Voice", "#fbf7e9"),
    ("chamber", "Strings & horn", "#afd0fd"),
    ("felt", "Piano & harp", "#d4dafc"),
    ("glass", "Glass", "#c1a3ef"),
    ("strings", "Air pad", "#8ba8ee"),
    ("body", "Bass", "#7eb5ff"),
    ("motor", "Pulse", "#79d8f5"),
    ("objects", "Contacts", "#f49c5a"),
    ("current", "Current", "#f1c588"),
    ("air", "Air", "#e2c7af"),
    ("field", "Liquid & land", "#f4cf75"),
]
LABELS = [
    (0, "Room"),
    (16, "Earth"),
    (25, "Sun"),
    (32, "Array"),
    (44, "Shadow"),
    (52, "Heat"),
    (60, "Fan"),
    (70, "Liquid"),
    (83, "Light"),
    (89, "Build"),
    (104, "Firefly"),
    (114.5, "Relay"),
    (124, "Terrain"),
    (134, "Signal"),
    (148 + 1 / 3, "Hello"),
]


def colour_strip(preview=False):
    # In each pair of frames sample the second. Retain 90 successive bands of
    # latitude across the image and condense the width in approximately linear light.
    bar = np.zeros((90, W, 3), dtype=np.uint8)
    for j in range(W):
        path = Path(f"build/negative/{j * 2 + 1:04}.rgb")
        if not path.exists() and preview:
            continue
        rgb = np.memmap(path, dtype="u1", mode="r", shape=(1080, 1920, 3))
        a = rgb[5::12, 4::8].astype("f") / 255
        bar[:, j] = np.minimum(255, 310 * np.mean(a * a, axis=1) ** 0.448).astype("u1")
        del rgb
    return Image.fromarray(bar)


def read(name):
    x, sr = sf.read(Path("build/session") / (name + ".wav"), dtype="float32", always_2d=True)
    assert sr == 48000 and x.shape == (156 * sr, 2)
    if name != "voice":
        # Reproduce the hard stop and the delayed return before the inlet opens.
        u = np.arange(len(x), dtype="f") / sr
        x *= (np.clip((65.125 - u) * 111, 0, 1) + np.clip((u - 69.40) * 6.1, 0, 1))[:, None]
    x = x.reshape(W, -1)
    rms = np.sqrt(np.mean(x * x, axis=1))
    hi = np.max(abs(x), axis=1)
    scale = hi.max()
    return (rms / scale) ** 0.51, (hi / scale) ** 0.51


def plot(target, preview):
    im = Image.new("RGB", (LEFT + W + 54, H), "#090f19")
    d = ImageDraw.Draw(im)

    def lettering(x, y, s, size, ink="#c8d8ea", anchor="lm", mono=False):
        font = "IBMPlexMono-Regular" if mono else "SpaceGrotesk"
        face = ImageFont.truetype("art/type/" + font + ".ttf", size)
        d.text((x, y), s, font=face, fill=ink, anchor=anchor)

    lettering(55, 65, "A Room with a View", 59, "#fff7e9")
    lettering(LEFT + W, 69, "WE GAVE THE SKY A MIND.    /    MUSIC AND SOUND", 23, "#a2bbd6", "rm", True)
    d.line((54, 124, LEFT + W, 124), "#455063")
    lettering(54, 199, "Picture", 27)
    im.paste(colour_strip(preview), (LEFT, 154))
    for t, s in LABELS:
        x = LEFT + round(t * 12)
        d.line((x, 245, x, 260), "#ccd5dd")
        lettering(x, 280, s, 21)
    for t in range(0, 157, 12):
        x = LEFT + 12 * t
        d.line((x, 315, x, 1080), "#263344")
        lettering(x, 1108, f"{t // 60:02}:{t % 60:02}", 20, "#b4c7dc", "mm", True)
    x0 = LEFT + round(65.125 * 12)
    x1 = LEFT + round(69.40 * 12)
    d.rectangle((x0, 315, x1, 1080), fill="#192535")
    for n, (bus, label, colour) in enumerate(BANDS):
        y = 350 + 66 * n + 15 * (n >= 1) + 15 * (n >= 7)
        ink = ImageColor.getrgb(colour)
        if n in (1, 7):
            d.line((54, y - 41, LEFT + W, y - 41), "#334052")
        lettering(55, y, label, 26, colour)
        d.line((LEFT, y, LEFT + W, y), "#222d3d")
        rms, pk = read(bus)
        dy = np.abs(np.arange(-31, 32)[:, None])
        bg = np.array(im.crop((LEFT, y - 31, LEFT + W, y + 32)), dtype="f")
        for v, b in [(pk, 0.39), (rms, 1.0)]:
            w = np.clip(v[None, :] * 31 - dy + 0.46, 0, 1)
            w[:, v < 0.02] = 0
            bg += (w[:, :, None] * b) * (np.array(ink) - bg)
        im.paste(Image.fromarray(np.uint8(bg)), (LEFT, y - 31))
    lettering(54, 1108, "Film time", 21, "#9fb3c9")
    lettering(
        54,
        1165,
        "Two frames per column    /    Bright core shows RMS    /    Outer edge shows peak    /    Each row scaled independently",
        18,
        "#96a9c1",
        mono=True,
    )
    lettering(LEFT + W, 1165, "01:05.125    AIR CUTS OUT", 18, "#f1c588", "rm", True)
    im.save(target)


if __name__ == "__main__":
    p = ArgumentParser(description=__doc__)
    p.add_argument("--preview", action="store_true", help="Allow incomplete picture while rendering")
    opt = p.parse_args()
    plot("build/score.png" if opt.preview else "docs/score.png", opt.preview)
