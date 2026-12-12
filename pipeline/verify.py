#!/usr/bin/env python3
"""Decode a complete screening print, inspect the frame clock, and check the 53 s stop."""

import argparse
import hashlib
import json
import re
import subprocess as sp
from fractions import Fraction
from pathlib import Path

import numpy as np
from scipy.signal import correlate

RATE = 48000
CUT = 53 * RATE
END = 60 * RATE
CUES = (0.62, 5.72, 8.74, 13.47, 18.01, 21.67, 25.4, 30.31, 34.69, 38.31, 40.45, 42.33, 46.34, 50.33, 52.71)


def check(ok, message):
    if not ok:
        raise ValueError(message)


def probe(path, *opts):
    report = sp.run(
        ["ffprobe", "-v", "error", "-print_format", "json", *opts, str(path)],
        capture_output=True,
        check=True,
    )
    check(not report.stderr, report.stderr.decode())
    return json.loads(report.stdout)


def read_audio(path, meter=False):
    args = ["ffmpeg", "-nostdin", "-hide_banner", "-nostats", "-xerror", "-i", str(path), "-map", "0:a:0"]
    if meter:
        args += ["-af", "ebur128=peak=true:framelog=verbose"]
    p = sp.run(args + ["-f", "f32le", "-"], capture_output=True, check=True)
    return np.frombuffer(p.stdout, dtype="<f4").reshape(-1, 2), p.stderr.decode()


def picture(movie, v):
    check((v["width"], v["height"]) == (1920, 1080), "Full HD dimensions required")
    check(v["sample_aspect_ratio"] == "1:1" and v["display_aspect_ratio"] == "16:9", "Pixel aspect")
    check(v["avg_frame_rate"] == v["r_frame_rate"] == "30/1", "Frame rate")
    check(v["nb_frames"] == "1800", "Frame count metadata")
    check(v["pix_fmt"] in ("yuv420p", "yuv420p10le", "yuv422p10le"), "Unknown pixel representation")
    for k in ("color_space", "color_primaries", "color_transfer"):
        check(v[k] == "bt709", f"Missing BT.709 {k}")
    if v["codec_name"] != "prores":
        check(v.get("color_range") == "tv", "Expected video range")
    if v["codec_name"] == "hevc":
        check(v["profile"] == "Main 10" and v["codec_tag_string"] == "hvc1", "HEVC compatibility flags")
    frames = probe(movie, "-select_streams", "v:0", "-show_frames", "-show_entries", "frame=pts,duration")[
        "frames"
    ]
    tick = Fraction(v["time_base"])
    check(len(frames) == 1800, "Decoded frame count")
    for i, f in enumerate(frames):
        check(f["pts"] * tick == Fraction(i, 30), f"Timestamp at frame {i}")
        check(f["duration"] * tick == Fraction(1, 30), f"Frame duration at {i}")
    print(
        f"  {v['codec_name']} {v['profile']} · {v['pix_fmt']} · {int(v['bit_rate']) / 1.0e6:.3f} Mb/s · all 1,800 frame timestamps correct"
    )


def sound(movie, a, reference):
    check(a["sample_rate"] == str(RATE) and a["channels"] == 2, "48 kHz stereo required")
    x, meter = read_audio(movie, True)
    check(END <= len(x) < END + 1024, "Audio length or codec padding")
    check(np.isfinite(x).all(), "Non-finite audio samples")
    check(not np.any(x[CUT:]), "Nonzero audio after the cut")
    last = int(np.flatnonzero(abs(x).max(axis=1) > 0)[-1])
    check(last >= CUT - 1600, "Music stopped before frame 1589")
    loudness = float(re.findall(r"I:\s+(-?[0-9.]+) LUFS", meter)[-1])
    peak = float(re.findall(r"Peak:\s+(-?[0-9.]+) dBFS", meter)[-1])
    check(peak <= -1.0, "Intersample peak too close to full scale")
    check(-16 <= loudness <= -12, "Outside the level window for this mix")
    print(
        f"  {a['codec_name']} · {loudness:.1f} LUFS · {peak:.1f} dBTP · last active sample {last:,} · silent through end"
    )
    if reference:
        source, _ = read_audio(reference)
        check(len(source) == END, "Score reference length")
        if a["codec_name"] == "pcm_s24le":
            check(np.array_equal(source, x[:END]), "PCM differs from score")
        matches = []
        for at in CUES:
            start = round(at * RATE)
            window = slice(start, start + RATE // 4)
            for ch in (0, 1):
                y = x[window, ch]
                z = source[window, ch]
                shift = int(correlate(y, z, method="fft").argmax()) - len(y) + 1
                check(shift == 0, f"Audio offset of {shift} samples near {at}s")
                matches.append(np.corrcoef(y, z)[0, 1])
        check(min(matches) > 0.98, "Low correlation with source")
        print(
            f"  {len(CUES)} cue windows × 2 channels · max offset 0 samples · minimum correlation {min(matches):.5f}"
        )


def verify(movie, reference):
    print(movie, flush=True)
    streams = probe(movie, "-show_streams", "-show_format")
    v, a = streams["streams"]
    check(v["codec_type"] == "video" and a["codec_type"] == "audio", "Stream order")
    for part in [v, a, streams["format"]]:
        check(
            float(part["duration"]) == 60.0 and float(part["start_time"]) == 0,
            "Expected exactly 60 s from zero",
        )
    picture(movie, v)
    sound(movie, a, reference)
    with movie.open("rb") as file:
        digest = hashlib.file_digest(file, "sha256").hexdigest()
    print(f"  SHA256 {digest}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("movies", nargs="+", type=Path)
    parser.add_argument(
        "--reference", type=Path, help="Original 24-bit WAV. The local score is used when present."
    )
    args = parser.parse_args()
    reference = args.reference
    if reference is None and Path("build/score.wav").exists():
        reference = Path("build/score.wav")
    for movie in args.movies:
        verify(movie, reference)
