"""Build stereo spaces and voice, then lay back print and undipped music-and-effects tracks."""

import sys
from pathlib import Path

import numpy as np
import pyloudnorm as pyln
import soundfile as sf
from read import script
from scipy import ndimage, signal
from studio import SR, N, env, filt, rms, room, time, zeros

session = Path("build/session")


def follower(a, half=0.064, look=0.022, fast=False):
    # Slope limiting at 1 kHz, with true peak detection in 1 ms buckets.
    m = np.max(abs(a).reshape(N // 48, -1), axis=1)
    seq = ndimage.maximum_filter1d(m, 1 + round(look * 2000), mode="constant")
    z = ndimage.gaussian_filter1d(seq, half * 1000)
    if fast:
        z = np.maximum(z, seq)
    return np.interp(np.arange(N) / 48, np.arange(len(z)), z).astype("f")


def read():
    x = zeros(N)
    times = []
    for j, (at, _, line) in enumerate(script()):
        f = Path("art/voice") / f"{j:02}.flac"
        y, sr = sf.read(f, dtype="f")
        assert sr == SR // 2 and y.ndim == 1, f
        y = signal.resample_poly(y, 2, 1)
        y = filt(y, 85, "highpass")
        # De-ess before the broadband compressor.
        high = filt(y, 6260, "highpass", 2)
        detector = np.sqrt(np.maximum(0, ndimage.uniform_filter1d(high * high, 701)))
        y -= high * (0.44 * np.clip((detector - 0.024) / 0.058, 0, 1))
        y += 0.112 * filt(y, [150, 416], "bandpass")
        y += 0.072 * filt(y, [2110, 4550], "bandpass")
        weight = pyln.Meter(SR).integrated_loudness(y.astype("float64"))
        y *= 10 ** ((-22.1 - weight) / 20)
        y *= env(time(len(y) / SR), 0.009, 0.027)
        start = round(at * SR)
        x[start : start + len(y)] = y
        times.append((start, len(y), line))
    peak = follower(x, 0.027, 0.043)
    x *= np.minimum(1, (0.28 / (peak + 1e-5)) ** 0.63) * 1.133
    y = np.stack((x, x), axis=1)
    y += room(y, 1.29, 0.016, 5010, 150) * 0.057
    sf.write(session / "voice.wav", y, SR, subtype="FLOAT")
    with open("exports/We-Gave-the-Sky-a-Mind.en.srt", "w") as z:

        def stamp(k):
            n = round(k * 1000 / SR)
            return f"00:{n // 60000:02}:{n // 1000 % 60:02},{n % 1000:03}"

        for j, (at, length, line) in enumerate(times):
            end = min(at + length + 0.23 * SR, (times[j + 1][0] if j < len(times) - 1 else N) - 0.14 * SR)
            if len(line) > 45:
                split = min(
                    [k for k, v in enumerate(line) if v == " "],
                    key=lambda k: abs(k - len(line) / 2) - (9 if line[k - 1] == "," else 0),
                )
                line = line[:split] + "\n" + line[split + 1 :]
            print(f"{j + 1}\n{stamp(at)} --> {stamp(end)}\n{line}\n", file=z)
    return y


def load(name):
    return sf.read(session / (name + ".wav"), dtype="f")[0]


def music():
    chamber = load("chamber") * 1.26
    piano = load("felt") * 1.36
    strings = load("strings") * 0.91
    bell = load("glass") * 0.95
    motor = load("motor")
    res = room(
        chamber * 0.53 + piano * 0.47 + strings * 0.24 + bell * 0.55 + motor * 0.14, 3.32, 0.024, 7520, 42
    )
    tracks = chamber + piano + strings + bell + motor + load("body") * 0.88 + res * 0.387
    sf.write(session / "music.wav", tracks, SR, subtype="FLOAT")


def layback(only_effects=False):
    m = load("music")
    y = load("voice")
    if (session / "fx.wav").is_file():
        s = load("fx")
    else:
        s = np.zeros_like(m)
    u = np.arange(N, dtype="f") / SR
    # Cut air as the last visible flecks leave the thirteen-bladed rotor.
    # The return opens into a dry, isolated speech line in vacuum.
    a = np.clip((65.125 - u) * 111, 0, 1) + np.clip((u - 69.40) * 6.1, 0, 1)
    m *= a[:, None]
    s *= a[:, None]
    a = follower(y, 0.23, 0.154)
    duck = np.clip((a - 0.009) / 0.21, 0, 1)[:, None]
    print("Voice, music, sound    ", rms(y), rms(m), rms(s), flush=True)
    prints = [("mix", False), ("instrumental", True), ("score", True)]
    if only_effects:
        prints = [("effects", True)]
    for title, raw in prints:
        a = m * 0.86 + s * 0.85
        if title == "score":
            a = m.copy()
        if title == "effects":
            a = s.copy()
        if not raw:
            a = (m * (1 - 0.34 * duck) + s * (1 - 0.27 * duck)) * 0.79
            a -= filt(a, [526, 4750], "bandpass") * (0.122 * duck)
            a += y
        a = filt(a, 25, "highpass")
        a *= env(u, 0.093, 0.67)[:, None]
        meter = pyln.Meter(SR)
        L = meter.integrated_loudness(a)
        # Let individual mechanical transients retain the larger crest factor.
        level = -18.6 if title == "effects" else -14.7
        a *= 10 ** ((level - L) / 20)
        limit = 10 ** (-1.65 / 20)
        m1 = np.max(abs(a), axis=1)
        pk = follower(m1, 0.045, 0.011, True)
        pk = ndimage.gaussian_filter1d(pk[::48], 3)
        gain = np.minimum(1, limit / (pk + 0.00001))
        a *= np.interp(u * 1000, np.arange(len(pk)), gain).astype("f")[:, None]
        a = np.clip(a, -limit, limit)
        print(
            title,
            "level before",
            round(L, 2),
            "rms",
            rms(a),
            "max",
            np.max(abs(a)),
            round(gain.min(), 3),
            flush=True,
        )
        sf.write("build/" + title + ".wav", a, SR, subtype="PCM_24")


if __name__ == "__main__":
    session.mkdir(parents=True, exist_ok=True)
    Path("exports").mkdir(exist_ok=True)
    if "voice" in sys.argv:
        read()
    if "music" in sys.argv:
        music()
    if "mix" in sys.argv:
        layback()
    if "effects" in sys.argv:
        layback(only_effects=True)
