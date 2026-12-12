"""Check the handoffs at low resolution, timeline coverage and physical budgets."""

from pathlib import Path
import subprocess
import json

import numpy as np
from render import RECIPE


def main():
    assert RECIPE[0][0] == 0 and RECIPE[-1][1] == 3744
    for row, nextrow in zip(RECIPE, RECIPE[1:]):
        a, b, n, shutter = row
        assert a < b and b == nextrow[0] and n >= 1 and 0 <= shutter <= 1
    sizing = json.loads(Path("build/sizing.json").read_text())
    assert round(sizing["period_s"] / 60, 1) == 96.5
    assert round(sizing["shadow_s"] / 60, 1) == 35.4
    assert round(sizing["energy_MWh"] * 1e3) == 590
    assert round(sizing["radiating_m2"], -1) == 1870
    assert 1 < sizing["solar_peak_MW"] < 1.03
    frames = [
        0,
        51,
        216,
        340,
        427,
        631,
        877,
        901,
        995,
        1160,
        1390,
        1560,
        1679,
        1706,
        1838,
        1941,
        2048,
        2217,
        2399,
        2461,
        2524,
        2664,
        2821,
        2903,
        2959,
        3007,
        3180,
        3278,
        3428,
        3467,
        3507,
        3621,
        3700,
        3743,
    ]
    w = 384
    h = w * 9 // 16
    args = ["build/film", w, frames[0], 3744, 1, 1, 0, *frames[1:]]
    with subprocess.Popen(list(map(str, args)), stdout=subprocess.PIPE) as proc:
        for i in frames:
            rgb = np.frombuffer(proc.stdout.read(w * h * 3), "u1")
            assert len(rgb) == w * h * 3, i
            if i == 0 or i == 3743:
                assert rgb.max() <= 4, (i, rgb.max())
            else:
                assert rgb.max() >= 37 and rgb.std() > 1.2, (i, rgb.max(), rgb.std())
        assert not proc.stdout.read(1)
        assert proc.wait() == 0
    print(f"Read {len(frames)} camera, geometry and typography checks")


if __name__ == "__main__":
    main()
