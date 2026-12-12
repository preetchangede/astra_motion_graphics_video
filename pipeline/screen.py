"""Decode every picture, inspect temporal and brightness changes and print time-coded strips."""

import argparse
from pathlib import Path
from subprocess import Popen, PIPE
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont


def examine(path, dest, step):
    dest = Path(dest)
    dest.mkdir(parents=True, exist_ok=True)
    font = ImageFont.truetype("art/type/IBMPlexMono-Regular.ttf", 12)
    w, h = 256, 144
    cols, rows = 6, 7
    n = cols * rows
    cv2.setNumThreads(1)
    cmd = [
        "ffmpeg",
        "-nostdin",
        "-v",
        "error",
        "-xerror",
        "-threads",
        "3",
        "-i",
        str(path),
        "-map",
        "0:v:0",
        "-vf",
        f"scale={w}:{h}:flags=area,format=rgb24",
        "-filter_threads",
        "1",
        "-fps_mode",
        "passthrough",
        "-f",
        "rawvideo",
        "-",
    ]
    items = []
    with Popen(cmd, stdout=PIPE) as reader:
        previous = np.zeros((h, w), np.uint8)
        last = previous
        for frame in range(3744):
            buf = reader.stdout.read(w * h * 3)
            if len(buf) != w * h * 3:
                raise RuntimeError(f"Incomplete playback at frame {frame}")
            im = np.frombuffer(buf, "u1").reshape(h, w, 3)
            lum = cv2.cvtColor(im, cv2.COLOR_RGB2GRAY)
            delta = cv2.absdiff(lum, previous)
            flash = np.minimum(delta, cv2.absdiff(last, previous))
            items.append(
                [
                    frame,
                    frame / 24,
                    lum.mean(),
                    lum.std(),
                    lum.max(),
                    delta.mean(),
                    flash.mean(),
                    cv2.absdiff(lum, last).mean(),
                ]
            )
            last = previous
            previous = lum
            if frame % step:
                continue
            j = frame // step % n
            if j == 0:
                out = Image.new("RGB", (w * cols, (h + 19) * rows), "#121722")
                draw = ImageDraw.Draw(out)
            x = (j % cols) * w
            y = (j // cols) * (h + 19)
            out.paste(Image.frombytes("RGB", (w, h), buf), (x, y))
            draw.text((x + 5, y + h + 1), f"{frame:04}     {frame / 24:06.2f}", font=font, fill="#becee6")
            if j == n - 1 or frame + step >= 3744:
                out.save(dest / f"{frame // step // n:02}.jpg", quality=92, subsampling=0)
        if reader.stdout.read(1):
            raise RuntimeError("More than 3744 frames")
        if reader.wait():
            raise RuntimeError("FFmpeg playback failed")
    a = np.array(items)
    np.savetxt(
        dest / "timeline.csv",
        a,
        delimiter=",",
        header="frame,time,mean,contrast,brightest,delta,overlap,delta2",
        fmt="%.5f",
    )

    def intervals(mask):
        bounds = np.nonzero(np.diff(np.r_[False, mask, False]))[0]
        return [(int(l), int(u - 1)) for l, u in bounds.reshape(-1, 2)]

    print("Dark intervals", intervals(a[:, 4] < 9))
    print("Static holds", [(l, u) for l, u in intervals(a[:, 5] < 0.07) if u - l > 5])
    print("Fast cuts", [(int(i), round(a[i, 5], 1)) for i in np.argsort(-a[:, 5])[:18]])
    faults = a[:, 6] - 0.69 * a[:, 7]
    print(
        "Check possible isolated pictures",
        [(int(i - 1), round(faults[i], 1)) for i in np.argsort(-faults)[:12]],
    )
    print("Read every frame", len(items))


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("movie")
    ap.add_argument("--directory", default="build/review")
    ap.add_argument("--step", type=int, default=12)
    args = ap.parse_args()
    examine(args.movie, args.directory, args.step)
