"""A dimensionless heat field over a stylized one-centimetre die. Not a calibrated thermal test."""

import numpy as np
import cv2

cv2.setNumThreads(1)
side = 512
y, x = np.mgrid[0:side, 0:side].astype("f") / side * 2 - 1
rng = np.random.default_rng(3324)
power = np.zeros_like(x)
when = np.zeros_like(x)
for j in range(10):
    for i in range(8):
        box = (np.abs(x + 1 - (i + 0.5) / 4) < 0.114) & (np.abs(y + 1 - (j + 0.5) / 5) < 0.087)
        power[box] = rng.uniform(0.33, 1.45) * (1.23 - 0.37 * (x[box] ** 2 + y[box] ** 2))
        when[box] = rng.uniform(-0.06, 0.07) + 0.109 * (x[box] + 1) + 0.024 * abs(y[box])
power[abs(x) < 0.054] = 1.21
var = rng.normal(0, 0.14, size=x.shape).astype("f")
T = power * 0
with open("build/thermal.bin", "wb") as file:
    for frame in range(96):
        u = frame / 95
        q = (
            0.055
            * power
            * (1 + 0.14 * np.cos(x * 9 + y * 5 - 18 * u) + var)
            * np.clip((u + 0.04 - when) * 13, 0, 1)
        )
        # Operator-split source term, then the heat kernel with a lossy boundary.
        T = 0.963 * cv2.GaussianBlur(T + q, (13, 13), 3.34, borderType=cv2.BORDER_CONSTANT)
        file.write(np.uint8(np.clip(T * 158, 0, 255)).tobytes())
print("96 heat fields")
