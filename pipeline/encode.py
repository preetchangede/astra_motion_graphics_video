#!/usr/bin/env python3
"""Encode native pictures and attach sound, chapters and optional English captions."""

from pathlib import Path
from argparse import ArgumentParser
from subprocess import Popen, run
from shutil import copyfileobj
import time

TITLE = "We Gave the Sky a Mind"
SLUG = TITLE.replace(" ", "-")
FPS = 24
LENGTH = 3744
DEST = Path("exports")
PROFILES = {
    "share": "1080p.mp4",
    "hevc": "1080p-HEVC.mp4",
    "master": "ProRes-HQ.mov",
    "archive": "Archive.mp4",
}
CHAPTERS = [
    (0, "A room with no windows"),
    (384, "A view"),
    (600, "Stored sunlight"),
    (1056, "Earth’s shadow"),
    (1248, "Every watt"),
    (1440, "The last breath"),
    (1680, "A way out"),
    (1992, "Invisible light"),
    (2136, "Assembly"),
    (2367, "A single particle"),
    (2496, "Firefly"),
    (2748, "The relay"),
    (2976, "One thousand square kilometres"),
    (3216, "A few pixels"),
    (3560, "Hello, Earth."),
]
COLOR = ["-color_range", "tv", "-colorspace", "bt709", "-color_trc", "bt709", "-color_primaries", "bt709"]
SIZE = 1920 * 1080 * 3


def index():
    out = Path("build/chapters.ffmeta")
    with out.open("w") as h:
        print(";FFMETADATA1", file=h)
        for i, (start, name) in enumerate(CHAPTERS):
            end = CHAPTERS[i + 1][0] if i + 1 < len(CHAPTERS) else LENGTH
            print(f"[CHAPTER]\nTIMEBASE=1/24\nSTART={start}\nEND={end}\ntitle={name}", file=h)
    return out


def options(kind, number, bitrate, stats, speed):
    fmt = {"hevc": "yuv420p10le", "master": "yuv422p10le"}.get(kind, "yuv420p")
    conversion = (
        "scale=iw:ih:out_color_matrix=bt709:in_range=full:out_range=tv:"
        "flags=lanczos+accurate_rnd+full_chroma_int,format="
        + fmt
        + ",setsar=1,setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv"
    )
    opt = ["-filter_threads", "2", "-vf", conversion] + COLOR
    if kind == "master":
        return opt + ["-c:v", "prores_ks", "-profile:v", "3", "-threads", "4", "-vendor", "apl0"]
    if kind == "hevc":
        params = (
            f"pass={number}:stats={stats}.log:pools=4:frame-threads=2:log-level=warning:"
            "keyint=96:min-keyint=12:aq-mode=3:aq-strength=0.694:qcomp=0.714:"
            "psy-rd=1.9:psy-rdoq=1.483:deblock=-1,-1:repeat-headers=0:colorprim=1:transfer=1:colormatrix=1"
        )
        return opt + [
            "-c:v",
            "libx265",
            "-tag:v",
            "hvc1",
            "-preset",
            speed or "medium",
            "-b:v",
            str(bitrate or 4860) + "k",
            "-x265-params",
            params,
        ]
    opt += [
        "-c:v",
        "libx264",
        "-preset",
        speed or "slow",
        "-profile:v",
        "high",
        "-level:v",
        "4.1",
        "-threads",
        "5",
        "-x264-params",
        "ref=4:keyint=96:min-keyint=12:aq-mode=3:aq-strength=0.668:qcomp=0.718:deblock=-1,-1:rc-lookahead=71:subme=9:me=umh",
    ]
    if kind == "archive":
        return opt + ["-crf", "12", "-maxrate", "58000k", "-bufsize", "62000k"]
    return opt + [
        "-b:v",
        str(bitrate or 4670) + "k",
        "-maxrate",
        "40000k",
        "-bufsize",
        "50000k",
        "-pass",
        str(number),
        "-passlogfile",
        stats,
    ]


def film(kind, output, rate, speed, trial=False):
    raw = Path("build/negative")
    seq = range(LENGTH)
    if trial:
        seq = [
            i for start in [170, 671, 1327, 1678, 2181, 2632, 3058, 3144] for i in range(start, start + 36)
        ]
    frames = [raw / f"{f:04}.rgb" for f in seq]
    for f in frames:
        if not f.exists() or f.stat().st_size != SIZE:
            raise ValueError(f"Missing or incomplete frame {f}")
    stats = "build/" + ("trial-" if trial else "") + kind
    part = output.with_suffix(".partial" + output.suffix)
    base = [
        "ffmpeg",
        "-nostdin",
        "-hide_banner",
        "-y",
        "-v",
        "warning",
        "-f",
        "rawvideo",
        "-s",
        "1920x1080",
        "-pix_fmt",
        "rgb24",
        "-r",
        str(FPS),
        "-i",
        "-",
        "-an",
    ]
    for n in [1, 2] if kind in ["share", "hevc"] else [0]:
        args = base + options(kind, n, rate, stats, speed)
        args += ["-f", "null", "-"] if n == 1 else [str(part)]
        print(" ".join(args), flush=True)
        start = time.monotonic()
        with Popen(args, stdin=-1) as proc:
            try:
                for i, f in enumerate(frames):
                    with open(f, "rb") as handle:
                        copyfileobj(handle, proc.stdin, 1 << 20)
                    if i > 0 and i % 240 == 0:
                        print(kind, n, i, f"{i / (time.monotonic() - start):.2f} fps", flush=True)
                proc.stdin.close()
                if proc.wait():
                    raise RuntimeError(f"{kind} pass {n} failed")
            finally:
                if proc.poll() is None:
                    proc.terminate()
        dt = time.monotonic() - start
        print(kind, n, len(frames), f"{dt:.1f} s, {len(frames) / dt:.2f} fps", flush=True)
    part.replace(output)


def layback(kind, video):
    out = DEST / (SLUG + "-" + PROFILES[kind])
    part = out.with_suffix(".partial" + out.suffix)
    srt = DEST / (SLUG + ".en.srt")
    args = [
        "ffmpeg",
        "-nostdin",
        "-y",
        "-v",
        "warning",
        "-i",
        str(video),
        "-i",
        "build/mix.wav",
        "-i",
        "build/instrumental.wav",
        "-i",
        str(srt),
        "-f",
        "ffmetadata",
        "-i",
        str(index()),
        "-map",
        "0:v:0",
        "-map",
        "1:a:0",
    ]
    dual = kind != "hevc"
    if dual:
        args += ["-map", "2:a:0"]
    if kind != "master":
        args += [
            "-map",
            "3:s:0",
            "-c:s",
            "mov_text",
            "-metadata:s:s:0",
            "language=eng",
            "-metadata:s:s:0",
            "handler_name=English",
            "-disposition:s:0",
            "0",
        ]
    args += [
        "-map_metadata",
        "-1",
        "-map_chapters",
        "4",
        "-c:v",
        "copy",
        "-ar",
        "48000",
        "-ac",
        "2",
        "-aspect",
        "16:9",
    ] + COLOR
    if kind == "master":
        args += ["-c:a", "pcm_s24le"]
    else:
        codec = "hevc" if kind == "hevc" else "h264"
        args += [
            "-bsf:v",
            codec
            + "_metadata=sample_aspect_ratio=1/1:colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1:video_full_range_flag=0",
            "-c:a",
            "aac",
            "-b:a:0",
            "288k" if kind == "share" else "320k",
        ]
        if dual:
            args += ["-b:a:1", "256k" if kind == "share" else "320k"]
        if kind == "hevc":
            args += ["-tag:v", "hvc1"]
    args += [
        "-metadata:s:a:0",
        "language=eng",
        "-disposition:a:0",
        "default",
        "-metadata:s:a:0",
        "handler_name=English · Full mix",
        "-metadata:s:a:0",
        "title=English · Full mix",
    ]
    if dual:
        args += [
            "-disposition:a:1",
            "0",
            "-metadata:s:a:1",
            "language=zxx",
            "-metadata:s:a:1",
            "handler_name=Music and effects",
            "-metadata:s:a:1",
            "title=Music and effects",
        ]
    args += [
        "-metadata",
        "title=" + TITLE,
        "-movflags",
        "+faststart+write_colr",
        "-video_track_timescale",
        "24000",
        str(part),
    ]
    run(args, check=True)
    part.replace(out)
    print(out, out.stat().st_size, flush=True)
    if kind in ("share", "hevc") and out.stat().st_size >= 100 * 1024**2:
        raise ValueError("Too large for a single GitHub object. Reduce --rate and repeat.")


def main():
    ap = ArgumentParser(description=__doc__)
    ap.add_argument("profiles", nargs="*", default=["share", "hevc"])
    ap.add_argument("--rate", type=int, help="target video rate in kilobits/s")
    ap.add_argument("--preset")
    ap.add_argument("--benchmark", action="store_true", help="eight representative 36-frame shots")
    choose = ap.add_mutually_exclusive_group()
    choose.add_argument("--video-only", action="store_true")
    choose.add_argument("--mux-only", action="store_true")
    a = ap.parse_args()
    DEST.mkdir(exist_ok=True)
    for kind in a.profiles:
        if kind not in PROFILES:
            ap.error(f"Unknown profile {kind}")
        vid = Path("build") / (
            ("trial-" if a.benchmark else "picture-") + kind + Path(PROFILES[kind]).suffix
        )
        if not a.mux_only:
            film(kind, vid, a.rate, a.preset, a.benchmark)
        if not a.video_only and not a.benchmark:
            layback(kind, vid)


if __name__ == "__main__":
    main()
