#!/usr/bin/env python3
"""Reduce the picture to a control voltage score. Input comes from pipeline/review.py."""

from pathlib import Path

import numpy as np


def measure():
    x = np.load("build/review/roll.npy", mmap_mode="r")
    rows = []
    for frame in x[:1590]:
        r, g, b = frame.astype("f").transpose(2, 0, 1) / 255
        luminance = r * 0.2126 + g * 0.7152 + b * 0.0722
        # Twelve scans from left to right, each spanning 16 columns.
        # The second row responds to warm light, the third to cold.
        scans = [luminance**2, np.maximum(r - b, 0) * r, np.maximum(b - r, 0) * b]
        rows.append(np.concatenate([c.reshape(108, 12, 16).mean(axis=(0, 2)) for c in scans]))
    out = np.clip(np.rint(np.array(rows) * 1000), 0, 1000).astype(int)
    Path("art").mkdir(exist_ok=True)
    np.savetxt("art/light.csv", out, fmt="%d", delimiter=",")


if __name__ == "__main__":
    measure()
