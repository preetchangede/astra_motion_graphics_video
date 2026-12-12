"""Moving storyboards and guide sound. Eight drawings per second."""

import subprocess
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
from math import sin, cos, pi
import numpy as np
import soundfile as sf

W, H = 640, 360
font = ImageFont.truetype("art/type/IBMPlexMono-Regular.ttf", 12)
display = ImageFont.truetype("art/type/SpaceGrotesk.ttf", 27)
board = [
    row.split("|")[1:3]
    for row in Path("docs/board.md").read_text().splitlines()
    if row.startswith("| ") and "–" in row
]
A = "#f99e46"
D = "#5caaff"
L = "#fff0d5"
S = "#3d5a7d"
sr = 24000
guide = sf.read("build/talk.wav")[0] * 0.73
sheet = Image.new("RGB", (4 * 400, 5 * 225))
for index, (interval, name) in enumerate(board):
    t0, t1 = map(float, interval.strip().split("–"))
    for j in range(int((t1 - t0) / 0.625)):
        at = int((t0 + j * 0.625) * sr)
        t = np.arange(min(len(guide) - at, sr * 3)) / sr
        ratio = 2 ** (
            ([0, 7, 14, 15, 10, 7, 5, 14][(index + j) % 8] + [0, -5, -2, 3][(index // 4) % 4]) / 12
        )
        if j == 0 or (j % 4 in [1, 3] and index not in [0, 9, 18, 19]):
            guide[at : at + len(t)] += (
                0.051 * np.sin(2 * pi * 110 * ratio * t) * np.exp(-t * 2) * (1 - np.exp(-50 * t))
            )
sf.write("build/guide.wav", guide, sr)
p = subprocess.Popen(
    "ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 640x360 -r 8 -i pipe: -i build/guide.wav -c:v libx264 -threads 2 -preset veryfast -crf 19 -pix_fmt yuv420p -c:a aac build/boards.mp4".split(),
    stdin=subprocess.PIPE,
)
for index, (interval, name) in enumerate(board):
    i = index
    t0, t1 = map(float, interval.strip().split("–"))
    for f in range(round(t0 * 8), round(t1 * 8)):
        t = f / 8
        u = (t - t0) / (t1 - t0)
        q = u * u * (3 - 2 * u)
        im = Image.new("RGB", (W, H), "#050912")
        pen = ImageDraw.Draw(im)

        def ln(a, b, col=L, r=1):
            pen.line([a, b], fill=col, width=r)

        def ring(x, y, r, c=L, h=1):
            pen.ellipse((x - r, y - r * h, x + r, y + r * h), outline=c)

        def tx(x, y, m):
            pen.text((x, y), m, anchor="mm", fill=L, font=display)

        def earth(x, y, r):
            ring(x, y, r, D)
            ring(x, y, r + 4, S)
            for s in range(1, 8):
                ring(x, y, r, s % 3 and S or D, s / 8)

        if i in [0, 18, 19]:
            txt = ["Hello, world.", "Hello, Earth.", "WE GAVE THE SKY A MIND."][[0, 18, 19].index(i)]
            tx(320, 180, txt[: int(min(1, u * 2.8) * len(txt))] + ("|" if (f // 4) % 2 and i != 19 else ""))
        if i in [1, 2]:
            for n in range(10):
                w = 25 * 1.39 ** (n + 1 - q * 2.2)
                pen.rectangle((320 - w, 180 - w * 0.77, 320 + w, 180 + w * 0.77), outline=S)
                ln((320 - w, 180 - w * 0.77), (320 - w, 175), D, 3)
                ln((320 + w, 185), (320 + w, 180 + w * 0.77), A, 3)
            for n in [-1, 1]:
                for m in [-1, 1]:
                    ln((320, 180), (320 + 330 * n, 180 + 254 * m), L)
        if i in [3, 7]:
            r = 400 - 110 * q if i == 3 else 110
            y = 145 + r - 67 * q if i == 3 else 178
            earth(320, y, r)
            if i == 3:
                ring(320, 160 - 120 * q, 24, A)
            else:
                ring(320, 180, 210, L, 0.41)
                ring(320 + 210 * cos(q * pi), 180 + 86 * sin(q * pi), 6, A)
        if i in [4, 9, 14]:
            for n in range(23):
                a = t * 0.54 + n * 2 * pi / 23
                r = 115 + q * 20
                ln(
                    (320 + 23 * cos(a), 180 + 23 * sin(a)),
                    (320 + r * cos(a + 0.52), 180 + r * sin(a + 0.52)),
                    [A, L, D][n % 3],
                    2,
                )
                ring(320, 180, 28 + 4 * n, S if i != 4 else A)
            if i == 14:
                tx(320, 180, "01"[int(u > 0.5)])
        if i in [5, 6, 11, 12, 13, 15]:
            for n in [-1, 1]:
                a = (0.14 + q * 0.8) if i != 15 else 1
                for j in range(12):
                    x = 320 + n * (35 + 20 * j * a)
                    y = 180 - 23 * (j % 2) * (1 - a)
                    ln((x, y - 62), (x, y + 62), D, 2)
                    for h in range(-3, 4):
                        ln(
                            (x, y + h * 20),
                            (x + n * 20 * a, 180 + h * 20 - 23 * ((j + 1) % 2) * (1 - a)),
                            S,
                        )
            for m in range(7):
                ring(320, 115 + m * 19, 30, A, 0.3)
                if i in [11, 12]:
                    for n in range(-5, 6):
                        ln((320 + n * 35, 115), (320 + n * 35 + q * 73, 110 - 70 * q), A)
        if i in [8, 10]:
            for n in range(14):
                y = 60 + n * 18
                x = 120 + n * 26
                pen.line([(40, y), (x, y), (x + 44, y + 44), (580, y + 44)], fill=S, width=2)
                k = 50 + 530 * ((q + n * 0.11) % 1)
                ln(
                    (k, y + min(44, max(0, k - x))),
                    (k + 13, y + min(44, max(0, k + 13 - x))),
                    A if i == 8 else D,
                    4,
                )
        if i == 16:
            earth(320, 440, 250)
            prev = (0, 0)
            for n in range(5):
                x = 40 + n * 130 + 60 * q
                y = 160 - 80 * sin(n * 0.72)
                ring(x, y, 7, L)
                if n:
                    ln(prev, (x, y), A)
                prev = x, y
        if i == 17:
            for m in range(6):
                for n in range(160):
                    x = n * 4
                    y = 150 + 23 * m + 40 * sin(x * 0.023 + m + q)
                    ln((x, y), (x, y + 27), S if m % 2 else D)
            ring(320, 149, 6 + q * 34, A)
        pen.rectangle((0, 323, 640, 359), fill="#0a1222")
        pen.text((18, 340), f"{t:06.2f}  " + name.strip().split(".")[0], font=font, anchor="lm", fill=L)
        if f == int((t0 + t1) * 4):
            sheet.paste(im.resize((400, 225)), ((i % 4) * 400, i // 4 * 225))
        p.stdin.write(im.tobytes())
p.stdin.close()
assert p.wait() == 0
sheet.save("build/board.jpg", quality=92)
