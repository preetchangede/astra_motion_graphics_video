#!/usr/bin/env python3
"""Measure compression against the rendered frames after the same RGB to YUV transform."""

import argparse
import json
import re
import subprocess as sp
from pathlib import Path

import numpy as np


def compare(movie, source):
    fmt = json.loads(
        sp.check_output(
            [
                "ffprobe",
                "-v",
                "error",
                "-select_streams",
                "v:0",
                "-show_entries",
                "stream=pix_fmt",
                "-of",
                "json",
                str(movie),
            ]
        )
    )["streams"][0]["pix_fmt"]
    base = Path("build") / ("similarity-" + re.sub(r"[^a-zA-Z0-9-]", "", movie.stem))
    ssim = base.with_suffix(".ssim")
    psnr = base.with_suffix(".psnr")
    graph = (
        "[0:v]scale=iw:ih:out_color_matrix=bt709:out_range=tv:flags=lanczos+accurate_rnd+full_chroma_int,"
        "setsar=1,format=" + fmt + ",split=2[r1][r2];[1:v]settb=1/30,split=2[v1][v2];"
        f"[v1][r1]ssim=stats_file={ssim}[s];[v2][r2]psnr=stats_file={psnr}[p]"
    )
    cmd = [
        "ffmpeg",
        "-v",
        "error",
        "-xerror",
        "-f",
        "rawvideo",
        "-pixel_format",
        "rgb24",
        "-video_size",
        "1920x1080",
        "-framerate",
        "30",
        "-i",
        "-",
        "-threads",
        "3",
        "-i",
        str(movie),
        "-filter_complex_threads",
        "3",
        "-filter_complex",
        graph,
        "-map",
        "[s]",
        "-map",
        "[p]",
        "-f",
        "null",
        "-",
    ]
    with sp.Popen(cmd, stdin=sp.PIPE) as proc:
        for i in range(1800):
            image = (source / f"{i:04d}.rgb").read_bytes()
            if len(image) != 1920 * 1080 * 3:
                raise ValueError(f"Invalid frame {i}")
            proc.stdin.write(image)
    if proc.returncode:
        raise RuntimeError("Comparison failed")
    data = np.array([float(v) for v in re.findall(r"All:([0-9.]+)", ssim.read_text())])
    mse = np.array([float(v) for v in re.findall(r"mse_avg:([0-9.]+)", psnr.read_text())])
    if len(data) != 1800 or len(mse) != 1800:
        raise ValueError(f"Measured {len(data)} SSIM and {len(mse)} PSNR frames")
    peak = 1023 if "10" in fmt else 255
    for a, b in [
        (0, 1800),
        (24, 1590),
        (24, 172),
        (172, 288),
        (288, 540),
        (540, 645),
        (645, 900),
        (900, 1110),
        (1110, 1260),
        (1260, 1475),
        (1475, 1590),
        (1590, 1800),
    ]:
        y = data[a:b]
        ps = 10 * np.log10(peak**2 / max(1e-10, mse[a:b].mean()))
        print(
            f"{a:04d}–{b - 1:04d}  SSIM {y.mean():.5f}   min {y.min():.5f} at {a + y.argmin():04d}   PSNR {ps:.2f} dB"
        )
    print("Inspect these frames", data.argsort()[:20])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("movie", type=Path)
    parser.add_argument("--source", type=Path, default=Path("build/negative"))
    args = parser.parse_args()
    compare(args.movie, args.source)
