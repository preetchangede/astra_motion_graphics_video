"""Build a band-limited planetary atlas. Keep the city emission isolated from the day plate."""

from pathlib import Path
import numpy as np
from PIL import Image
import cv2

cv2.setNumThreads(3)
rng = np.random.default_rng(23)


def image(n, mode):
    return np.asarray(Image.open("art/earth/" + n).convert(mode)).astype("f") / 255


def resize(a, shape, interp=cv2.INTER_CUBIC):
    return cv2.resize(a, shape, interpolation=interp)


def noise(s, w, h):
    return resize(rng.normal(0, 1, (h // s, w // s)).astype("f"), (w, h))


def quant(x):
    return np.uint8(np.clip(x * 255 + 0.5, 0, 255))


def write(f, a):
    for i in range(6):
        f.write(a.tobytes())
        a = resize(a, (a.shape[1] // 2, a.shape[0] // 2), cv2.INTER_AREA)


Path("build").mkdir(exist_ok=True)
with open("build/globe.bin", "wb") as f:
    day = image("earth-blue-marble.jpg", "RGB")
    night = image("earth-night.jpg", "RGB")
    water = image("water_4k.png", "L")
    height = image("elev_bump_4k.jpg", "L")
    land = day * day
    land = (land * np.array([0.73, 0.81, 0.94], np.float32) + 0.3 * np.mean(land, 2, keepdims=True)) * 0.72
    bathy = np.clip(day[:, :, 2] - 0.055, 0, 0.74)
    ocean = np.stack([0.003 + 0.017 * bathy**2, 0.012 + 0.22 * bathy**2, 0.031 + 0.37 * bathy**2], axis=2)
    ground = np.sqrt(np.maximum(0, water[:, :, None] * ocean + (1 - water[:, :, None]) * land))
    lights = np.maximum(0, night[:, :, 0] * 1.9 - night[:, :, 2] * 0.2 - 0.055)
    lights = lights * (1 - water * 0.74)
    a = np.dstack([quant(ground), quant(water)])
    write(f, a)
    write(f, np.dstack((quant(lights**0.85), quant(height))))
    c = image("fair_clouds_4k.png", "RGBA")
    c = c[:, :, 0] * c[:, :, 3]
    h, w = 4096, 8192
    x, y = np.meshgrid(np.arange(w, dtype="f") / 2, np.arange(h, dtype="f") / 2)
    for s, j in ((54, 3), (19, 1.8), (7, 1.05), (3, 0.6), (1, 0.25)):
        x += noise(s, w, h) * j
        y += noise(s, w, h) * j
    raw = cv2.remap(c, x, y, cv2.INTER_CUBIC, borderMode=cv2.BORDER_WRAP)
    del x, y
    dust = 0
    for s, j in ((29, 0.07), (11, 0.068), (5, 0.058), (2, 0.06), (1, 0.045)):
        dust = dust + noise(s, w, h) * j
    density = np.clip(
        raw * 1.25 + np.sqrt(np.maximum(raw, 0)) * dust * 1.74 + np.maximum(0, dust - 0.18) * 0.42, 0, 1
    )
    write(f, quant(density))
print("Prepared surface, terrain, cities and high cloud decks")
