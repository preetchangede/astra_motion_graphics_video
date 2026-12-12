#!/usr/bin/env python3
"""Render a range from the 24 Hz timeline. Each frame is an atomic, uncompressed cache entry."""

import argparse
import os
import subprocess
import time
from pathlib import Path

# [in, out), number of spatial/temporal exposures, shutter in frame units
RECIPE = [
    (0, 88, 1, 0.0),
    (88, 108, 5, 0.40),
    (108, 264, 5, 0.49),
    (264, 350, 4, 0.46),
    (350, 384, 7, 0.5),
    (384, 516, 6, 0.49),
    (516, 600, 4, 0.46),
    (600, 768, 4, 0.48),
    (768, 772, 4, 0.50),
    (772, 888, 5, 0.50),
    (888, 906, 9, 0.49),
    (906, 971, 5, 0.48),
    (971, 1056, 7, 0.48),
    (1056, 1248, 3, 0.46),
    (1248, 1290, 4, 0.46),
    (1290, 1392, 5, 0.51),
    (1392, 1440, 5, 0.45),
    (1440, 1492, 6, 0.49),
    (1492, 1590, 8, 0.58),
    (1590, 1650, 7, 0.51),
    (1650, 1658, 5, 0.47),
    (1658, 1680, 6, 0.47),
    (1680, 1800, 5, 0.52),
    (1800, 1844, 8, 0.57),
    (1844, 1888, 4, 0.50),
    (1888, 2005, 6, 0.51),
    (2005, 2136, 8, 0.51),
    (2136, 2246, 6, 0.52),
    (2246, 2292, 6, 0.49),
    (2292, 2367, 4, 0.5),
    (2367, 2496, 7, 0.50),
    (2496, 2592, 5, 0.49),
    (2592, 2748, 8, 0.50),
    (2748, 2786, 6, 0.5),
    (2786, 2856, 4, 0.48),
    (2856, 2896, 5, 0.46),
    (2896, 2952, 5, 0.48),
    (2952, 2976, 8, 0.52),
    (2976, 3072, 4, 0.5),
    (3072, 3144, 5, 0.56),
    (3144, 3216, 4, 0.5),
    (3216, 3252, 4, 0.5),
    (3252, 3312, 2, 0.48),
    (3312, 3348, 4, 0.48),
    (3348, 3464, 4, 0.516),
    (3464, 3497, 11, 0.58),
    (3497, 3560, 2, 0.46),
    (3560, 3636, 2, 0.42),
    (3636, 3744, 1, 0),
]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("first", type=int, nargs="?", default=0)
    p.add_argument("end", type=int, nargs="?", default=3744, help="exclusive")
    p.add_argument("--width", type=int, default=1920)
    p.add_argument("--samples", type=int, help="override recipe, 1 for fast preview")
    p.add_argument("--step", type=int, default=1)
    p.add_argument("--force", action="store_true")
    p.add_argument("--dest", type=Path)
    p.add_argument("--binary", default="build/film")
    a = p.parse_args()
    assert 0 <= a.first < a.end <= 3744 and a.step > 0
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
