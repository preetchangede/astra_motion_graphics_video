"""Two signed flow directions, convection filaments and fine granulation.
The renderer wraps this field around a sphere and advects it differentially."""

import cv2
import numpy as np

cv2.setNumThreads(2)
R = np.random.default_rng(427)
w, h = 4096, 2048


def noise(period):
    v = R.standard_normal((max(2, int(h / period)), int(w / period))).astype("f")
    a = np.pad(v, ((0, 0), (2, 2)), mode="wrap")
    return cv2.resize(a, (w + 4 * period, h), interpolation=cv2.INTER_CUBIC)[:, 2 * period : 2 * period + w]


def cascade(d):
    return sum(noise(k) * v for k, v in d)


def loc(a, x, y):
    return cv2.remap(a, x, y, cv2.INTER_CUBIC, borderMode=cv2.BORDER_WRAP)


def field():
    return cascade([(256, 0.41), (128, 0.29), (64, 0.19), (32, 0.13), (16, 0.095), (8, 0.04)])


x, y = np.meshgrid(np.arange(w, dtype="f"), np.arange(h, dtype="f"))
a, b = field(), field()
cx, cy = x + 68 * a, y + 71 * b
rx, ry = x + 53 * loc(a, cx, cy), y + 56 * loc(b, cx, cy)
rx += noise(4) * 0.86 + noise(2) * 0.41
ry += noise(4) * 0.86 + noise(2) * 0.41
plumes = loc(cascade([(256, 0.38), (128, 0.4), (32, 0.19), (16, 0.09)]), rx, ry)
strata = loc(cascade([(64, 0.51), (32, 0.34), (16, 0.18), (8, 0.13), (2, 0.05)]), rx, ry)
strata2 = loc(field(), rx, ry)
ropes = np.exp(-np.abs(strata) * 9) + 0.6 * np.exp(-np.abs(strata2) * 16)
flares = np.clip(plumes * 0.61 + 0.44, 0, 1.4) ** 4
s = 0.18 + plumes * 0.082 + (0.26 + 0.4 * plumes) * ropes + 0.24 * flares
s += 0.072 * strata + 0.063 * strata2 + 0.019 * noise(3)
fine = cascade([(10, 0.18), (5, 0.31), (2, 0.24), (1, 0.185)])
fine = 0.48 + 0.38 * loc(fine, x + noise(5) * 0.74, y + noise(5) * 0.74)
s = s * 0.73 + 0.16 * fine


def quant(j):
    return np.uint8(np.clip(j * 255, 0, 255))


out = np.dstack([quant(s), quant(fine), quant(0.5 + 0.31 * a), quant(0.5 + 0.31 * b)])
with open("build/sun.bin", "wb") as f:
    for j in range(6):
        f.write(out.tobytes())
        out = cv2.resize(out, (out.shape[1] // 2, out.shape[0] // 2), interpolation=cv2.INTER_AREA)
cv2.imwrite("build/sun.jpg", quant(s))
