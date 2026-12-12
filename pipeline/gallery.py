"""Project stills and a six-shot animated extract from native exposed frames."""

import argparse
from pathlib import Path
from PIL import Image


def read_frame(f):
    source = Path("build/negative") / f"{f:04}.rgb"
    return Image.frombytes("RGB", (1920, 1080), source.read_bytes())


def stills():
    out = Path("docs/stills")
    out.mkdir(parents=True, exist_ok=True)
    choices = {
        "corridor": 298,
        "cities": 405,
        "sun": 684,
        "wafer": 833,
        "orbit": 1209,
        "copper": 1407,
        "air": 1504,
        "liquid": 1705,
        "infrared": 2043,
        "bus": 2229,
        "vote": 2448,
        "eye": 2522,
        "firefly": 2664,
        "link": 2806,
        "terrain": 3010,
        "forest": 3155,
        "sensor": 3278,
        "embers": 3438,
        "fold": 3469,
    }
    for name, frame in choices.items():
        read_frame(frame).save(out / f"{name}.jpg", quality=94, subsampling=0, optimize=True)


def loop():
    film = []
    for a, b in [(332, 410), (656, 694), (1480, 1514), (2022, 2056), (2194, 2230), (2936, 3028)]:
        for i in range(a, b, 2):
            film.append(read_frame(i).resize((624, 351), Image.Resampling.LANCZOS))
    for i in range(4):
        blank = Image.new("RGB", film[0].size)
        for j in [i, -1 - i]:
            film[j] = Image.blend(blank, film[j], 0.1 + 0.224 * i)
    times = [round(1000 * (i + 1) / 12) - round(1000 * i / 12) for i in range(len(film))]
    film[0].save(
        "docs/preview.webp",
        duration=times,
        loop=0,
        quality=84,
        method=4,
        save_all=True,
        append_images=film[1:],
    )
    with Image.open("docs/preview.webp") as check:
        assert check.n_frames == len(film)
        for i in range(len(film)):
            check.seek(i)
            check.load()
    print("Read back", len(film), "frames of the loop")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--stills", action="store_true")
    args = parser.parse_args()
    stills()
    if not args.stills:
        loop()
