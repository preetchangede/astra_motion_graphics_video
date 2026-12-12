#!/usr/bin/env python3
"""Inspect a whole picture sequence or a delivered movie without a GUI.

Generate a per-frame contact roll, motion/exposure data and an index of
large changes. Every frame contributes. No frames are silently skipped.
"""

import argparse
import subprocess as sp
from pathlib import Path

import numpy as np
from PIL import Image


def scan(movie, dest):
    w, h = 192, 108
    dest.mkdir(exist_ok=True, parents=True)
    pipe = None
    if movie.is_dir():

        def frame(i):
            raw = (movie / f"{i:04d}.rgb").read_bytes()
            assert len(raw) == 1920 * 1080 * 3, f"Wrong length at frame {i}"
            pic = Image.frombytes("RGB", (1920, 1080), raw).resize((w, h), Image.Resampling.BOX)
            return np.asarray(pic)
    else:
        proc = sp.Popen(
            [
                "ffmpeg",
                "-v",
                "error",
                "-i",
                str(movie),
                "-map",
                "0:v:0",
                "-vf",
                f"scale={w}:{h}:flags=area",
                "-pix_fmt",
                "rgb24",
                "-fps_mode",
                "passthrough",
                "-f",
                "rawvideo",
                "-",
            ],
            stdout=sp.PIPE,
        )
        pipe = proc.stdout

        def frame(i):
            return np.frombuffer(pipe.read(w * h * 3), np.uint8).reshape(h, w, 3)

    values = []
    prev = np.zeros((h, w, 3), dtype="f")
    roll = np.zeros((1800, h, w, 3), dtype="B")
    for i in range(1800):
        pic = frame(i)
        roll[i] = pic
        a = pic.astype("f")
        dif = np.abs(a - prev)
        values.append(
            [i, round(i / 30, 5), a.mean(), a.max(), dif.mean(), (dif > 65).mean(), (a > 252).mean()]
        )
        prev = a
    if pipe:
        assert not pipe.read(1), "More than 1800 frames"
        assert proc.wait() == 0
    np.save(dest / "roll.npy", roll)
    report = np.array(values)
    np.savetxt(
        dest / "light.csv",
        report,
        fmt="%.6f",
        header="frame,second,mean,max,abs_change,big_change,white",
        delimiter=",",
    )
    for start in range(0, 1800, 100):
        sheet = (
            roll[start : start + 100]
            .reshape(10, 10, h, w, 3)
            .transpose(0, 2, 1, 3, 4)
            .reshape(10 * h, 10 * w, 3)
        )
        Image.fromarray(sheet).save(dest / f"{start:04d}.jpg", quality=94, subsampling=0)
    dif = report[:, 4]
    print("Largest frame changes", np.argsort(-dif)[:18])
    jumps = dif[1:-1] - 0.5 * (dif[2:] + dif[:-2])
    print("Largest isolated changes", np.argsort(-jumps)[:20] + 1)
    print("Dark frames after onset before cut", np.where((report[24:1590, 3] < 25))[0] + 24)
    print("Identical reduced images before stop", np.where(dif[24:1590] == 0)[0] + 24)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("movie", type=Path, nargs="?", default=Path("build/negative"))
    parser.add_argument("--dest", type=Path, default=Path("build/review"))
    a = parser.parse_args()
    scan(a.movie, a.dest)
