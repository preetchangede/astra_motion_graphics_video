#!/usr/bin/env python3
"""Render a range from the 30 Hz timeline. Each frame is an atomic, uncompressed cache entry."""

import argparse
import os
import subprocess
import time
from pathlib import Path

# [in, out), number of spatial/temporal exposures, shutter in frame units
RECIPE = [
    (0, 80, 4, 0.47),
    (80, 172, 6, 0.46),
    (172, 206, 7, 0.48),
    (206, 288, 5, 0.40),
    (288, 405, 4, 0.37),
    (405, 540, 5, 0.42),
    (540, 645, 5, 0.39),
    (645, 720, 5, 0.46),
    (720, 825, 4, 0.41),
    (825, 915, 5, 0.42),
    (915, 1065, 4, 0.40),
    (1065, 1110, 7, 0.50),
    (1110, 1170, 5, 0.40),
    (1170, 1240, 4, 0.47),
    # LEDs leaving the racks cover tens of pixels within an exposure.
    # Raise the temporal resolution before opening the matrix.
    (1240, 1251, 12, 0.47),
    (1251, 1260, 18, 0.39),
    (1260, 1277, 26, 0.28),
    (1277, 1292, 16, 0.34),
    (1292, 1345, 12, 0.40),
    (1345, 1375, 10, 0.425),
    (1375, 1402, 6, 0.41),
    (1402, 1438, 12, 0.47),
    (1438, 1475, 4, 0.46),
    (1475, 1573, 6, 0.46),
    (1573, 1589, 24, 0.38),
    (1589, 1590, 6, 0.46),
    (1590, 1800, 1, 0),
]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("first", type=int, nargs="?", default=0)
    p.add_argument("end", type=int, nargs="?", default=1800, help="exclusive")
    p.add_argument("--width", type=int, default=1920)
    p.add_argument("--samples", type=int, help="override recipe, 1 for fast preview")
    p.add_argument("--step", type=int, default=1)
    p.add_argument("--force", action="store_true")
    p.add_argument("--dest", type=Path)
    p.add_argument("--binary", default="build/film")
    a = p.parse_args()
    assert 0 <= a.first < a.end <= 1800 and a.step > 0
    assert a.width >= 256 and a.width % 16 == 0
    if a.samples is not None and not 1 <= a.samples <= 64:
        p.error("Use between 1 and 64 subframes")
    preview = a.width != 1920 or a.samples is not None
    root = a.dest or Path(f"build/test-{a.width}" if preview else "build/negative")
    root.mkdir(parents=True, exist_ok=True)
    size = a.width * (a.width * 9 // 16) * 3
    os.environ.setdefault("OMP_NUM_THREADS", "4")
    os.environ.setdefault("OMP_WAIT_POLICY", "PASSIVE")

    def path(f):
        return root / f"{f:04d}.rgb"

    def finished(f):
        return not a.force and path(f).exists() and path(f).stat().st_size == size

    start = time.monotonic()
    for first, end, samples, shutter in RECIPE:
        first = max(a.first, first)
        first += (a.first - first) % a.step
        end = min(a.end, end)
        f = first
        while f < end:
            if finished(f):
                f += a.step
                continue
            stop = f + a.step
            while stop < end and not finished(stop):
                stop += a.step
            stop = min(stop, end)
            args = [a.binary, a.width, f, stop, a.step, a.samples or samples, shutter]
            print(" ".join(map(str, args)), flush=True)
            proc = subprocess.Popen(list(map(str, args)), stdout=subprocess.PIPE)
            try:
                while f < stop:
                    data = proc.stdout.read(size)
                    if len(data) != size:
                        raise RuntimeError(f"Truncated render at frame {f}")
                    tmp = path(f).with_suffix(".part")
                    tmp.write_bytes(data)
                    tmp.replace(path(f))
                    f += a.step
                if proc.wait():
                    raise RuntimeError("Renderer exited with errors")
            finally:
                proc.stdout.close()
                if proc.poll() is None:
                    proc.terminate()
                    proc.wait()
    print(f"Negative {root} ready in {time.monotonic() - start:.1f}s", flush=True)


if __name__ == "__main__":
    main()
