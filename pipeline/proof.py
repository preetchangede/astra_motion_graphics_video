"""Real-time picture and sound proof from exposed frames, with an optional fade."""

from pathlib import Path
import subprocess, sys

first, stop = map(int, sys.argv[1:3])
name = sys.argv[3]
dur = (stop - first) / 24
t = first / 24
cmd = [
    "ffmpeg",
    "-y",
    "-v",
    "error",
    "-f",
    "rawvideo",
    "-s",
    "1920x1080",
    "-pix_fmt",
    "rgb24",
    "-r",
    "24",
    "-i",
    "pipe:",
    "-ss",
    str(t),
    "-t",
    str(dur),
    "-i",
    "build/mix.wav",
    "-filter_threads",
    "2",
    "-vf",
    "scale=1280:720:flags=lanczos:out_color_matrix=bt709,format=yuv420p",
    "-c:v",
    "libx264",
    "-preset",
    "veryfast",
    "-crf",
    "15",
    "-threads",
    "3",
    "-color_primaries",
    "bt709",
    "-color_trc",
    "bt709",
    "-colorspace",
    "bt709",
    "-af",
    f"afade=t=out:st={dur - 0.27}:d=0.27",
    "-c:a",
    "aac",
    "-b:a",
    "256k",
    "-movflags",
    "faststart",
    name,
]
with subprocess.Popen(cmd, stdin=subprocess.PIPE) as p:
    for i in range(first, stop):
        p.stdin.write(Path(f"build/negative/{i:04d}.rgb").read_bytes())
    p.stdin.close()
    assert p.wait() == 0
