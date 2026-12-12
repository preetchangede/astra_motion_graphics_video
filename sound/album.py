"""Lossless listening editions, all with the same sample zero as the film."""

import subprocess as sp
from pathlib import Path
import soundfile as sf


def track(source, slug, title, number):
    path = Path("exports") / f"{slug}.flac"
    assert sf.info(f"build/{source}.wav").frames == 7_488_000
    sp.run(
        [
            "ffmpeg",
            "-nostdin",
            "-loglevel",
            "error",
            "-y",
            "-i",
            f"build/{source}.wav",
            "-metadata",
            "album=We Gave the Sky a Mind",
            "-metadata",
            f"title={title}",
            "-metadata",
            f"track={number}",
            "-c:a",
            "flac",
            "-compression_level",
            "7",
            str(path),
        ],
        check=True,
    )
    info = sf.info(path)
    assert (
        info.frames == 7_488_000
        and info.samplerate == 48000
        and info.channels == 2
        and info.subtype == "PCM_24"
    )
    print(path, path.stat().st_size)


if __name__ == "__main__":
    track("score", "A-Room-with-a-View", "A Room with a View", 1)
    track("instrumental", "We-Gave-the-Sky-a-Mind-Music-and-Effects", "Music and effects", 2)
    track("mix", "We-Gave-the-Sky-a-Mind-Full-Mix", "We Gave the Sky a Mind", 3)
