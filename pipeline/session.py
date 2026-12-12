#!/usr/bin/env python3
"""Pack the isolated score buses, instructions and frame/sample markers for a DAW."""

import csv
import io
import subprocess as sp
from pathlib import Path
from zipfile import ZIP_STORED, ZipFile

import numpy as np
from scipy.io.wavfile import read

TRACKS = ["root", "harmony", "voice", "glass", "body", "detail", "air", "space"]
MARKS = [
    (0, "Sand"),
    (172, "Quartz fracture"),
    (240, "Silicon"),
    (315, "Crystal draw"),
    (405, "Wafer fan"),
    (540, "Engineering"),
    (645, "Descent"),
    (720, "Gate assembly"),
    (825, "Routing"),
    (900, "Compute"),
    (975, "Package separates"),
    (1065, "Cooling assembly"),
    (1110, "Fleet"),
    (1170, "Racks"),
    (1260, "Intelligence"),
    (1380, "Trefoil"),
    (1500, "Iris"),
    (1590, "Full mute"),
    (1630, "First letter"),
    (1703, "Black"),
    (1716, "Title"),
    (1800, "End, exclusive"),
]


def marker_list():
    out = io.StringIO()
    csv_file = csv.writer(out)
    csv_file.writerow(["cue", "frame", "sample_pair", "timecode_30_ndf"])
    for f, name in MARKS:
        m, s = divmod(f // 30, 60)
        csv_file.writerow([name, f, f * 1600, f"00:{m:02d}:{s:02d}:{f % 30:02d}"])
    return out.getvalue()


def lossless(bus):
    src = Path("build") / f"stem-{bus}.wav"
    rate, samples = read(src)
    assert rate == 48000 and samples.shape == (2880000, 2)
    assert np.isfinite(samples).all() and abs(samples).max() < 1
    tmp = Path("build") / f"stem-{bus}.flac"
    sp.run(
        [
            "ffmpeg",
            "-y",
            "-v",
            "error",
            "-i",
            str(src),
            "-map_metadata",
            "-1",
            "-c:a",
            "flac",
            "-compression_level",
            "8",
            "-sample_fmt",
            "s32",
            "-bits_per_raw_sample",
            "24",
            str(tmp),
        ],
        check=True,
    )
    data = sp.check_output(["ffmpeg", "-v", "error", "-i", str(tmp), "-f", "f32le", "-"])
    delta = abs(np.frombuffer(data, dtype="<f4").reshape(-1, 2) - samples)
    if delta.max() > 1.01 * 2**-23:
        raise RuntimeError(f"Stem conversion error in {bus}")
    print(f"{bus:10s}   peak {abs(samples).max():.4f}   max conversion error {delta.max():.2e}", flush=True)
    return tmp


def bundle():
    path = Path("exports/Cut-Carrier-Stems.zip")
    path.parent.mkdir(exist_ok=True)
    tmp = path.with_suffix(".part")
    with ZipFile(tmp, "w", compression=ZIP_STORED) as out:
        out.write("docs/stems.md", "Cut-Carrier/README.md")
        out.writestr("Cut-Carrier/Markers.csv", marker_list())
        for i, bus in enumerate(TRACKS):
            out.write(lossless(bus), f"Cut-Carrier/{i + 1:02d}-{bus}.flac")
    with ZipFile(tmp) as archive:
        assert archive.testzip() is None
        assert len(archive.infolist()) == 10
    tmp.replace(path)
    print(path, path.stat().st_size)


if __name__ == "__main__":
    bundle()
