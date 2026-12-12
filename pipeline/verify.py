"""Audit streams, chapters, timeline continuity, captions, sound offsets and entire-file decode."""

import argparse
import hashlib
import json
import subprocess as sp
from pathlib import Path

import numpy as np
import pyloudnorm as pyln
import soundfile as sf
from encode import CHAPTERS, DEST, FPS, LENGTH, SLUG
from scipy.signal import correlate

rate = 48000
count = rate * LENGTH // FPS


def probe(movie):
    return json.loads(
        sp.check_output(
            [
                "ffprobe",
                "-v",
                "error",
                "-show_chapters",
                "-show_format",
                "-show_streams",
                "-of",
                "json",
                str(movie),
            ]
        )
    )


def check_audio(movie, i, ref, pcm):
    raw = sp.check_output(
        [
            "ffmpeg",
            "-v",
            "error",
            "-xerror",
            "-nostdin",
            "-i",
            str(movie),
            "-map",
            f"0:a:{i}",
            "-f",
            "f32le",
            "-",
        ]
    )
    out = np.frombuffer(raw, "<f4").reshape(-1, 2)
    assert count <= len(out) < count + 1024, len(out)
    out = out[:count]
    assert np.isfinite(out).all()
    expected, sr = sf.read(ref, dtype="float32", always_2d=True)
    assert expected.shape == out.shape and sr == rate
    if pcm:
        assert np.array_equal(expected, out)
    offsets = []
    similarity = []
    for start in (
        1.14,
        13.04,
        30.31,
        44.88,
        61.631,
        69.84,
        83.27,
        96.221,
        102.018,
        115.21,
        130.5,
        141.12,
        149.21,
        152.227,
    ):
        l = round(start * rate)
        u = l + rate
        x = out[l:u].mean(axis=1)
        y = expected[l:u].mean(axis=1)
        c = correlate(x, y, method="fft")
        offsets.append(int(c.argmax() - len(x) + 1))
        similarity.append(float(c.max() / (np.linalg.norm(x) * np.linalg.norm(y))))
    assert max(map(abs, offsets)) <= 1 and min(similarity) > 0.97, (offsets, similarity)
    loudness = float(pyln.Meter(rate).integrated_loudness(out))
    assert -15.6 < loudness < -13.9, loudness
    assert np.abs(out).max() < 1
    silence = float(np.max(abs(out[int(65.196 * rate) : int(66.148 * rate)])))
    assert silence < 1.0e-3, silence
    return {
        "index": i,
        "integrated_lufs": round(loudness, 2),
        "sample_peak_dbfs": round(float(20 * np.log10(np.abs(out).max())), 2),
        "worst_offset_samples": max(map(abs, offsets)),
        "min_correlation": round(min(similarity), 6),
        "lossless": pcm,
        "samples": count,
    }


def audit(movie):
    data = probe(movie)

    def streams(kind):
        return [d for d in data["streams"] if d["codec_type"] == kind]

    (v,) = streams("video")
    assert (v["width"], v["height"]) == (1920, 1080)
    assert v["sample_aspect_ratio"] == "1:1" and v["display_aspect_ratio"] == "16:9"
    assert float(v["start_time"]) == 0 and float(v["duration"]) == LENGTH / FPS
    assert v["r_frame_rate"] == v["avg_frame_rate"] == "24/1" and int(v["nb_frames"]) == LENGTH
    assert [v[f] for f in ("color_space", "color_transfer", "color_primaries")] == ["bt709"] * 3
    assert round(float(data["format"]["duration"]) * rate) == count
    assert (
        v["pix_fmt"] == {"h264": "yuv420p", "hevc": "yuv420p10le", "prores": "yuv422p10le"}[v["codec_name"]]
    )
    pts = sp.check_output(
        [
            "ffprobe",
            "-v",
            "error",
            "-select_streams",
            "v:0",
            "-show_packets",
            "-show_entries",
            "packet=pts_time",
            "-of",
            "csv=p=0",
            str(movie),
        ]
    )
    assert np.max(abs(np.sort(np.fromstring(pts.decode(), sep="\n")) - np.arange(LENGTH) / FPS)) < 0.000002
    audio = streams("audio")
    assert len(audio) == (1 if v["codec_name"] == "hevc" else 2)
    assert audio[0]["disposition"]["default"] == 1
    if len(audio) == 2:
        assert audio[1]["disposition"]["default"] == 0
    for a in audio:
        assert a["codec_name"] == ("pcm_s24le" if movie.suffix == ".mov" else "aac")
        assert int(a["sample_rate"]) == rate and int(a["channels"]) == 2
        assert abs(float(a["duration"]) - 156) < 0.0001 and abs(float(a["start_time"])) < 0.0001
    if movie.suffix == ".mp4":
        assert len(streams("subtitle")) == 1
        srt = sp.check_output(
            ["ffmpeg", "-v", "error", "-i", str(movie), "-map", "0:s:0", "-c:s", "srt", "-f", "srt", "-"]
        ).decode()
        ref = (DEST / (SLUG + ".en.srt")).read_text()
        assert srt.split() == ref.split() and srt.count("-->") == 33
    assert len(data["chapters"]) == len(CHAPTERS)
    for c, (start, name) in zip(data["chapters"], CHAPTERS):
        assert abs(float(c["start_time"]) - start / 24) < 0.0011
        assert c["tags"]["title"] == name
    sp.run(
        [
            "ffmpeg",
            "-v",
            "error",
            "-xerror",
            "-threads",
            "3",
            "-i",
            str(movie),
            "-map",
            "0:v:0",
            "-f",
            "null",
            "-",
        ],
        check=True,
    )
    sounds = [
        check_audio(movie, i, Path("build") / ref, a["codec_name"] == "pcm_s24le")
        for i, (ref, a) in enumerate(zip(("mix.wav", "instrumental.wav"), audio))
    ]
    with movie.open("rb") as f:
        checksum = hashlib.file_digest(f, "sha256").hexdigest()
    return {
        "name": movie.name,
        "frames": LENGTH,
        "width": v["width"],
        "height": v["height"],
        "codec": v["codec_name"],
        "bits_per_second": int(v["bit_rate"]),
        "duration": float(v["duration"]),
        "captions": len(streams("subtitle")),
        "audio": sounds,
        "chapters": len(CHAPTERS),
        "sha256": checksum,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("films", nargs="*", type=Path)
    args = parser.parse_args()
    movies = args.films or sorted(DEST.glob(SLUG + "-*.mp4")) + sorted(DEST.glob(SLUG + "-*.mov"))
    assert movies
    for movie in movies:
        result = audit(movie)
        print(json.dumps(result, indent=2), flush=True)
        Path("build", movie.stem + ".json").write_text(json.dumps(result, indent=2) + "\n")


if __name__ == "__main__":
    main()
