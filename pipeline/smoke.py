#!/usr/bin/env python3
"""Exercise the argument parser, every renderer and both end cards at preview size."""

import subprocess
from PIL import Image, ImageStat


def test():
    width = 640
    frames = (
        0,
        111,
        182,
        344,
        480,
        615,
        688,
        811,
        897,
        992,
        1104,
        1212,
        1312,
        1460,
        1565,
        1593,
        1690,
        1708,
        1746,
    )
    for f in frames:
        r = subprocess.run(["build/film", str(width), str(f), str(f + 1), "1", "1"], capture_output=True)
        if r.returncode:
            raise RuntimeError(r.stderr.decode())
        image = Image.frombytes("RGB", (width, width * 9 // 16), r.stdout)
        brightest = max(x[1] for x in image.getextrema())
        if f in (0, 1708):
            assert brightest == 0, (f, brightest)
        else:
            assert brightest > 44 and max(ImageStat.Stat(image).stddev) > 1, (f, brightest)
    print(f"Checked {len(frames)} exposures, including the dark holds.")


if __name__ == "__main__":
    test()
