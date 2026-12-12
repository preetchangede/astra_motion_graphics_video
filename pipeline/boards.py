"""Make a low-cost moving storyboard and a temporary musical timing pass.
Run in the repository root. 30fps, matching the negative.
"""

import subprocess
from math import cos, exp, pi, sin
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.io.wavfile import write

Path("build").mkdir(exist_ok=True)
gold = "#ff9933"
white = "#f1f1e8"
grey = "#516070"
blue = "#46ddea"
black = "#07090a"


def s(a, b, t):
    x = min(1, max(0, (t - a) / (b - a)))
    return x * x * (3 - 2 * x)


def vec(a, r):
    return np.array([r * cos(a), r * sin(a)])


def rect(center, x, y, c, w=1, r=0):
    pts = [
        center + vec(r, x * i) + vec(r + pi * 0.5, y * j) for i, j in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
    ]
    if w:
        d.line(list(map(tuple, pts + [pts[0]])), fill=c, width=w)
    else:
        d.polygon(list(map(tuple, pts)), fill=c)


def circle(p, x, y, c, w=1):
    d.ellipse([tuple(p - [x, y]), tuple(p + [x, y])], outline=c, width=w or 1, fill=None if w else c)


def word(p, txt, sz):
    font = ImageFont.truetype("art/type/IBMPlexMono-Regular.ttf", sz)
    d.text(tuple(p), txt, font=font, fill=white, anchor="mm")


def board(frame):
    global d
    t = frame / 30
    im = Image.new("RGB", (640, 360), "black")
    d = ImageDraw.Draw(im)
    o = np.array([320.0, 180.0])
    if 0.45 < t < 5.734:
        r = 305 - 208 * s(1.4, 4.6, t)
        pts = [
            o + vec(i * 0.785 + t * 0.253, r * v)
            for i, v in enumerate([1, 1, 0.84, 0.92, 0.88, 1.15, 1.1, 0.88])
        ]
        d.polygon(list(map(tuple, pts)), fill="#362714", outline=gold)
        for i, p in enumerate(pts):
            d.line([tuple(p), tuple(o + (pts[i - 1] - o) * 0.65), tuple(pts[(i + 2) % 8])], fill=gold)
        if t > 4.6:
            d.line(
                [tuple(o + vec(-1.25, r)), (309, 155), (340, 172), tuple(o + vec(2, r * s(4.7, 5.6, t)))],
                fill=white,
                width=3,
            )
    if 5.733 < t < 9.68:
        for i in range(330):
            r = (
                (0.42 + 0.7 * (i * 0.117 % 1))
                * (78 + 165 * (1 - exp(-(t - 5.733) * 6)) + 55 * s(6.2, 7.7, t))
                * (1 - s(7.67, 9.68, t))
            )
            p = o + vec(i * 2.4 + 0.32 * t + 4 * s(7, 10, t), r) * [1, 1 - 0.72 * s(7, 9.7, t)]
            rect(p, 1 + i % 7, 2, gold if i % 4 else white, 0, i + 0.41 * t)
    if 8 < t < 14.2:
        lift = s(10, 12.9, t)
        for i in range(8):
            r = (127 + i * 33) * s(8, 10.5, t)
            circle(o + [0, 100 * lift], r, r * 0.28, gold if i % 3 == 0 else "#743b10", 2)
        if lift:
            p = o + [0, 114 * lift]
            rect(p - [0, 121 * lift], 73, 121 * lift, grey, 0)
            for i in range(19):
                circle(p - [0, 13 * i * lift], 73, 19, white if i % 18 == 0 else grey)
    if 13 < t < 21.5:
        count = 25
        f = s(13, 15.2, t)
        for i in range(count):
            if i < 24 and t > 17:
                continue
            a = s(14 + i * 0.055, 16.16 + i * 0.055, t)
            p = o + vec(-0.34, -95 + (i - 12) * 10 * f + 189 * a)
            if i == 24:
                p = p * (1 - a) + o * a
            r = 86 + 51 * a + 1600 * s(18.9, 22.1, t)
            w = r * (0.15 + 0.68 * a)
            circle(p, w, r, white if i % 6 else gold, 2)
        for i in range(-10, 11):
            for j in range(-6, 7):
                k = 15 + 315 * s(19, 21.8, t)
                if (i * i * 0.9 + j * j) < 52 and i < 16 * s(18, 20, t) - 7:
                    rect(o + [i * k, j * k], k * 0.46, k * 0.47, blue)
    if 21.5 <= t < 30.5:
        h = 92 * s(23.8, 26, t)
        u = 1 + 4 * s(29, 30.5, t)
        for j in range(-5, 6):
            for i in range(-7, 8):
                p = o + np.array([i * 64 + j * 19, j * 37]) / u
                rect(p, 22 / u, 14 / u, grey)
                for k in range(3):
                    a = h * s(23.8 + k * 0.25, 25.91 + k * 0.25, t) / u
                    rect(p + [k * 9 / u, -a * 0.5], 2 / u, a * 0.5, white)
            if t > 26.8:
                rect(o + [0, j * 34 - 63 + 80 * s(27, 28.4, t)], 340, 5, gold, 0)
        if t < 24:
            for i in range(9):
                r = 75 * (1 + (i + 2 * t) % 9)
                rect(o, r, r * 0.64, grey, 7)
    if 30.5 <= t < 39:
        for j in range(7):
            base = 230 - 112 * s(30.5, 32, t)
            offset = (j - 3) * 46 * s(31.45, 33, t) * (1 - s(33.65, 35.15, t))
            p = o + [0, offset]
            rect(p, base, base * (1 - 0.76 * s(31, 33, t)), gold if j == 2 else grey, 3, -0.13)
        for i in range(13):
            if t > 35:
                rect(o + [(i - 6) * 26, 0], 6, 89 * s(35, 36, t), white, 2)
    if 38 < t < 43:
        for i in range(22):
            x = 26 * 1.15 ** (i + (t * 4) % 1)
            for sign in (-1, 1):
                for j in range(-7, 8):
                    rect(
                        o + [sign * x, j * x * 0.087],
                        x * 0.058,
                        x * 0.03,
                        blue if i < (t - 39) * 14 else grey,
                        1,
                    )
    if 42 < t < 53:
        a = s(43, 50, t)
        for i in range(715):
            q = np.array([(i % 33 - 16) * 14, (i // 33 - 10) * 12])
            p = o + q * (1 - a) + vec(i * 2.4 + t, 58 + (i * 0.13 % 1) * 114) * a
            p = o + (p - o) * (1 - s(52.45, 53, t))
            rect(p, 1.4, 2, blue if i % 5 else white, 0)
        if 47 < t < 52.8:
            circle(o, 64 * a, 64 * a, gold, 2)
    if 53 <= t < 57:
        j = int(13 * s(54.2, 55.9, t))
        word(o, "Hello, world."[:j] + ("▏" if int(3 * t) % 2 else ""), 24)
    if 57.42 <= t < 59.9:
        word(o, "WE TAUGHT ROCKS TO THINK.", 24)
    return im


def guide():
    audio = np.zeros(48000 * 60)
    for i, f in enumerate(
        [
            15,
            45,
            90,
            135,
            150,
            163,
            172,
            182,
            205,
            240,
            267,
            300,
            315,
            360,
            390,
            405,
            *range(420, 470, 4),
            480,
            510,
            540,
            585,
            615,
            645,
            665,
            686,
            707,
            720,
            749,
            762,
            789,
            802,
            825,
            846,
            870,
            900,
            930,
            960,
            990,
            1020,
            1035,
            1050,
            1065,
            1095,
            1110,
            1155,
            1170,
            1200,
            1230,
            1260,
            *range(1290, 1530, 15),
            *range(1530, 1588, 5),
        ]
    ):
        u = np.arange(38000) / 48000
        fr = [184.997, 277.18, 369.994, 415.3, 554.365][i % 5]
        amp = 0.11 if f % 15 == 0 else 0.065
        x = np.sin(2 * pi * fr * u) * np.exp(-u * 12) + np.sin(2 * pi * fr * 2.36 * u) * np.exp(-u * 35)
        if f % 60 == 0 or f in (172, 645, 825):
            x += 2 * np.sin(2 * pi * 46.249 * u) * np.exp(-u * 4)
        audio[f * 1600 : f * 1600 + len(u)] += x * amp
    audio[1590 * 1600 :] = 0
    write("build/guide.wav", 48000, (audio * 30000).astype("int16"))


if __name__ == "__main__":
    guide()
    p = subprocess.Popen(
        "ffmpeg -loglevel error -y -f rawvideo -pixel_format rgb24 -s 640x360 -r 30 -i - -i build/guide.wav -c:v libx264 -preset veryfast -crf 18 -pix_fmt yuv420p -c:a aac build/boards.mp4".split(),
        stdin=subprocess.PIPE,
    )
    for i in range(1800):
        p.stdin.write(board(i).tobytes())
    p.stdin.close()
    assert p.wait() == 0
