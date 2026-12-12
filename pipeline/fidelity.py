"""Measure frame-by-frame structural similarity to the exact converted encoder input."""

import argparse
import json
import re
import subprocess as sp
from pathlib import Path

import numpy as np
from encode import CHAPTERS, FPS, LENGTH, options


def compare(path):
    profile = sp.check_output(
        [
            "ffprobe",
            "-v",
            "error",
            "-select_streams",
            "v:0",
            "-show_entries",
            "stream=codec_name",
            "-of",
            "csv=p=0",
            path,
        ],
        text=True,
    ).strip()
    kind = {"hevc": "hevc", "h264": "share", "prores": "master"}[profile]
    flags = options(kind, 1, None, "", None)
    conversion = flags[flags.index("-vf") + 1]
    report = Path("build") / (path.stem + "-ssim.log")
    # set both streams on exactly the same clock before framesync
    filters = (
        f"[0:v]{conversion}[ref];[1:v]settb=1/{FPS}[test];[test][ref]ssim=shortest=1:stats_file={report}[q]"
    )
    sp.run(
        [
            "ffmpeg",
            "-v",
            "error",
            "-xerror",
            "-nostdin",
            "-threads",
            "1",
            "-f",
            "image2",
            "-framerate",
            str(FPS),
            "-pixel_format",
            "rgb24",
            "-video_size",
            "1920x1080",
            "-start_number",
            "0",
            "-vcodec",
            "rawvideo",
            "-i",
            "build/negative/%04d.rgb",
            "-threads",
            "2",
            "-i",
            path,
            "-filter_complex_threads",
            "2",
            "-filter_complex",
            filters,
            "-map",
            "[q]",
            "-f",
            "null",
            "-",
        ],
        check=True,
    )
    ssim = np.array([float(x) for x in re.findall(r"All:([0-9.]+)", report.read_text())])
    assert len(ssim) == LENGTH and np.isfinite(ssim).all()

    def metrics(first, end):
        y = ssim[first:end]
        return {
            "mean": float(y.mean().round(6)),
            "minimum": float(y.min()),
            "frame": first + int(y.argmin()),
        }

    results = {"complete": metrics(0, LENGTH)}
    for i, (f, title) in enumerate(CHAPTERS):
        last = CHAPTERS[i + 1][0] if i + 1 < len(CHAPTERS) else LENGTH
        results[title] = metrics(f, last)
    report.with_suffix(".json").write_text(json.dumps(results, indent=2) + "\n")
    print(path.name, results["complete"], flush=True)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("movies", type=Path, nargs="+")
    for path in p.parse_args().movies:
        compare(path)
