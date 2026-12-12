"""Cut a sound workprint from exposed frames. Fill any gaps with fast single exposures."""

from pathlib import Path
import subprocess as sp
import argparse
import os

import numpy as np
import cv2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--size", type=int, default=624, help="preview width in pixels")
    parser.add_argument("--output", default="build/Screening.mp4")
    parser.add_argument("--start", type=int, default=0)
    parser.add_argument("--end", type=int, default=3744)
    a = parser.parse_args()
    assert 0 <= a.start < a.end <= 3744
    assert a.size % 16 == 0 and 256 <= a.size < 1920

    def master(i):
        return Path(f"build/negative/{i:04}.rgb")

    def lo(i):
        return Path(f"build/test-{a.size}/{i:04}.rgb")

    def missing(i):
        return not master(i).exists() and not lo(i).exists()

    needed = [i for i in range(a.start, a.end) if missing(i)]
    if needed:
        os.environ.setdefault("OMP_NUM_THREADS", "2")
        os.environ.setdefault("OMP_WAIT_POLICY", "PASSIVE")
        player = sp.Popen(
            list(map(str, ["build/film", a.size, needed[0], 3744, 1, 1, 0] + needed[1:])), stdout=sp.PIPE
        )
        lo(needed[0]).parent.mkdir(exist_ok=True)
        size = a.size * (a.size * 9 // 16) * 3
        for i in needed:
            data = player.stdout.read(size)
            if len(data) != size:
                raise RuntimeError(f"Short frame {i}")
            lo(i).write_bytes(data)
        player.stdout.close()
        if player.wait():
            raise RuntimeError("Failed to render gaps")
    cv2.setNumThreads(1)
    cmd = [
        "ffmpeg",
        "-nostdin",
        "-v",
        "warning",
        "-y",
        "-f",
        "rawvideo",
        "-pix_fmt",
        "rgb24",
        "-s",
        "960x540",
        "-r",
        "24",
        "-i",
        "-",
        "-ss",
        str(a.start / 24),
        "-t",
        str((a.end - a.start) / 24),
        "-i",
        "build/mix.wav",
        "-filter_threads",
        "1",
        "-vf",
        "scale=iw:ih:out_color_matrix=bt709:out_range=tv,format=yuv420p",
        "-vcodec",
        "libx264",
        "-threads",
        "3",
        "-preset",
        "veryfast",
        "-crf",
        "16",
        "-color_primaries",
        "bt709",
        "-color_trc",
        "bt709",
        "-colorspace",
        "bt709",
        "-c:a",
        "aac",
        "-b:a",
        "256k",
        "-metadata",
        "title=WE GAVE THE SKY A MIND.    /    Workprint",
        "-movflags",
        "+faststart",
        a.output,
    ]
    with sp.Popen(cmd, stdin=sp.PIPE) as proc:
        for i in range(a.start, a.end):
            big = master(i).is_file()
            f = master(i) if big else lo(i)
            image = np.fromfile(f, "u1").reshape((-1, 1920 if big else a.size, 3))
            frame = cv2.resize(image, (960, 540), interpolation=cv2.INTER_AREA if big else cv2.INTER_CUBIC)
            proc.stdin.write(frame.tobytes())
            if i % 240 == 0:
                print(f"Encoded {i}", flush=True)
        proc.stdin.close()
        assert proc.wait() == 0


if __name__ == "__main__":
    main()
