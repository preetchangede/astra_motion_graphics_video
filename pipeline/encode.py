#!/usr/bin/env python3
"""Encode an independent video pass and mux the same 48 kHz print into each deliverable."""

import argparse
import subprocess as sp
from pathlib import Path
from shutil import copyfileobj

base = "We-Taught-Rocks-to-Think"
dest = Path("exports")
profiles = {
    "master": ("1080p-Master", "mp4"),
    "share": ("1080p", "mp4"),
    "prores": ("ProRes-HQ", "mov"),
    "proof": ("proof", "mp4"),
}


def encode(profile, output):
    raw = Path("build/negative")
    frames = [raw / f"{i:04d}.rgb" for i in range(1800)]
    for frame in frames:
        assert frame.stat().st_size == 1920 * 1080 * 3, f"Missing or invalid {frame}"
    cmd = [
        "ffmpeg",
        "-y",
        "-hide_banner",
        "-loglevel",
        "warning",
        "-stats",
        "-f",
        "rawvideo",
        "-pix_fmt",
        "rgb24",
        "-r",
        "30",
        "-s",
        "1920x1080",
        "-i",
        "-",
        "-an",
        "-filter_threads",
        "3",
    ]
    convert = (
        "scale=iw:ih:out_color_matrix=bt709:out_range=tv:flags=lanczos+accurate_rnd+full_chroma_int"
        ",setsar=1,setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv"
    )
    tags = [
        "-color_range",
        "tv",
        "-colorspace",
        "bt709",
        "-color_trc",
        "bt709",
        "-color_primaries",
        "bt709",
    ]
    presets = {
        "share": [
            "-vf",
            convert + ",format=yuv420p",
            "-c:v",
            "libx264",
            "-preset",
            "slow",
            "-b:v",
            "7750k",
            "-profile:v",
            "high",
            "-level:v",
            "4.1",
            "-maxrate",
            "42000k",
            "-bufsize",
            "50000k",
            "-threads",
            "5",
            "-x264-params",
            "ref=4:keyint=90:min-keyint=15:aq-mode=3:aq-strength=0.63:qcomp=0.71:"
            "deblock=-1,-1:rc-lookahead=65:subme=9:me=umh:"
            "zones=1146,1192,b=1.43/1258,1276,b=1.23/1488,1579,b=1.15",
        ],
        "proof": [
            "-vf",
            convert.replace("iw:ih", "960:540") + ",format=yuv420p",
            "-c:v",
            "libx264",
            "-preset",
            "veryfast",
            "-threads",
            "5",
            "-crf",
            "16",
        ],
        "master": [
            "-vf",
            convert + ",format=yuv420p10le",
            "-c:v",
            "libx265",
            "-tag:v",
            "hvc1",
            "-preset",
            "slow",
            "-b:v",
            "12800k",
        ],
        "prores": [
            "-vf",
            convert + ",format=yuv422p10le",
            "-c:v",
            "prores_ks",
            "-profile:v",
            "3",
            "-threads",
            "4",
        ],
    }
    part = output.with_suffix(".part" + output.suffix)
    for number in [1, 2] if profile in ("master", "share") else [0]:
        opts = cmd + presets[profile] + tags
        if profile == "share":
            opts += ["-pass", str(number), "-passlogfile", "build/avc"]
        if profile == "master":
            params = (
                f"pass={number}:stats=build/hevc.log:pools=4:frame-threads=2:log-level=warning:"
                "keyint=72:min-keyint=15:aq-mode=3:aq-strength=0.76:qcomp=0.71:"
                "psy-rd=1.9:psy-rdoq=1.51:deblock=-1,-1"
            )
            opts += ["-x265-params", params]
        opts += ["-f", "null", "-"] if number == 1 else [str(part)]
        print(" ".join(opts), flush=True)
        proc = sp.Popen(opts, stdin=sp.PIPE)
        try:
            for frame in frames:
                with frame.open("rb") as f:
                    copyfileobj(f, proc.stdin, 1024 * 1024)
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError("video encoder failed")
        finally:
            if proc.poll() is None:
                proc.terminate()
                proc.wait()
    part.replace(output)


def mux(profile, video, out):
    opts = [
        "ffmpeg",
        "-loglevel",
        "error",
        "-y",
        "-i",
        str(video),
        "-i",
        "build/score.wav",
        "-map",
        "0:v:0",
        "-map",
        "1:a:0",
        "-map_metadata",
        "-1",
        "-c:v",
        "copy",
        "-ar",
        "48000",
        "-ac",
        "2",
        "-aspect",
        "16:9",
        "-color_primaries",
        "bt709",
        "-colorspace",
        "bt709",
        "-color_trc",
        "bt709",
        "-color_range",
        "tv",
    ]
    if profile == "prores":
        opts += ["-c:a", "pcm_s24le"]
    else:
        # Explicit VUI for decoders that ignore the MP4 colr and pasp atoms.
        codec = "hevc" if profile == "master" else "h264"
        opts += [
            "-bsf:v",
            codec + "_metadata=sample_aspect_ratio=1/1:colour_primaries=1:"
            "transfer_characteristics=1:matrix_coefficients=1:video_full_range_flag=0",
        ]
        # AAC overlap can ring into the silent reveal. Keep a 30 ms
        # guard on the encode input. The last decoded nonzero sample
        # stays inside the last sounding video frame (1589).
        fade = 53 * 48000 - 1440 - 768
        opts += [
            "-af",
            f"afade=t=out:ss={fade}:ns=768:curve=qsin",
            "-c:a",
            "aac",
            "-b:a",
            "320k" if profile != "proof" else "256k",
        ]
    if profile == "master":
        opts += ["-tag:v", "hvc1"]
    opts += [
        "-metadata",
        "title=We Taught Rocks to Think",
        "-metadata:s:a:0",
        "handler_name=Cut / Carrier",
        "-movflags",
        "+faststart",
        "-video_track_timescale",
        "30000",
        str(out),
    ]
    sp.run(opts, check=True)
    print(out, out.stat().st_size)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profiles", nargs="*", default=["share", "master"])
    parser.add_argument("--video-only", action="store_true")
    parser.add_argument("--mux-only", action="store_true")
    args = parser.parse_args()
    dest.mkdir(exist_ok=True)
    assert not (args.mux_only and args.video_only)
    for profile in args.profiles:
        name, suffix = profiles[profile]
        file = Path("build") / ("image-" + profile + "." + suffix)
        if not args.mux_only:
            encode(profile, file)
        if not args.video_only:
            mux(profile, file, dest / (base + "-" + name + "." + suffix))
