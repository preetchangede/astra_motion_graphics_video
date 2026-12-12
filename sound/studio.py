"""Stereo print stage, sample mapping, deterministic resonators and artificial spaces."""

from functools import lru_cache
from pathlib import Path
from math import pi
import numpy as np
from scipy import signal
import soundfile as sf

SR = 48000
END = 156
N = SR * END
tau = 2 * pi
zeros = lambda n: np.zeros(n, dtype=np.float32)
rand = np.random.default_rng(419)


def count(d):
    return max(1, round(SR * d))


def time(d):
    return np.arange(count(d), dtype="f") * (1 / SR)


def env(t, a=0.01, r=0.1):
    a = max(0.0007, a)
    r = max(0.001, r)
    return (
        np.sin((pi * 0.5) * np.clip(t / a, 0, 1)) ** 2
        * np.sin((pi * 0.5) * np.clip((t[-1] - t) / r, 0, 1)) ** 2
    )


def pitch(n):
    return 440 * 2 ** ((n - 69) / 12)


def noise(n):
    return rand.standard_normal(n, dtype="f")


def filt(src, cut, kind="lowpass", order=2):
    sos = signal.butter(order, cut, fs=SR, btype=kind, output="sos").astype("f")
    return signal.sosfilt(sos, src, axis=0)


def normalize(a, peak=1):
    return (a * (peak / (np.max(abs(a)) + 1e-7))).astype("f")


def rms(a):
    return np.sqrt(np.mean(np.square(a), dtype=float))


def warp(a, t, factor=1):
    pos = np.minimum((t * SR * factor).astype(np.float64), len(a) - 1.02)
    i = pos.astype(np.int32)
    f = (pos - i).astype("f")
    if a.ndim == 2:
        f = f[:, None]
    return a[i] * (1 - f) + a[i + 1] * f


class Reel:
    def __init__(self, *names):
        self.lines = {s: np.zeros((N, 2), "f") for s in names}

    def add(self, b, at, x, level=1, pan=0, width=0.7):
        offset = round(at * SR)
        if offset >= N or len(x) == 0:
            return
        maxlen = min(len(x), N - offset)
        into = self.lines[b][max(0, offset) : offset + maxlen]
        x = x[max(0, -offset) : maxlen]
        if isinstance(pan, np.ndarray):
            pan = pan[max(0, -offset) : maxlen]
        theta = (1 + pan) * pi / 4
        if x.ndim == 1:
            into[:, 0] += x * (np.cos(theta) * level)
            into[:, 1] += x * (np.sin(theta) * level)
        else:
            mid = (x[:, 0] + x[:, 1]) * 0.5
            side = (x[:, 0] - x[:, 1]) * (0.5 * width)
            into[:, 0] += (mid + side) * (np.cos(theta) * level)
            into[:, 1] += (mid - side) * (np.sin(theta) * level)

    def save(self, n=None):
        root = Path("build/session")
        root.mkdir(parents=True, exist_ok=True)
        for key, a in self.lines.items():
            if n is not None and key not in n:
                continue
            print(
                f"{key:14s} rms {20 * np.log10(rms(a) + 1.0e-9):.1f}dB   peak {np.max(abs(a)):.3f}",
                flush=True,
            )
            sf.write(root / (key + ".wav"), a, SR, subtype="FLOAT")

    def echo(self, src, at, until, spacing, feedback=0.41, n=5):
        x = self.lines[src]
        a = x[count(at) : count(until)].copy()
        for j in range(1, n + 1):
            a = filt(a, 4200)
            i = count(at + spacing * j)
            if i >= len(x):
                break
            x[i : i + len(a)] += a[: len(x) - i, :: (-1 if j % 2 else 1)] * (feedback**j)


keys = {}
for p in Path("art/ensemble").glob("*.flac"):
    name, n = p.stem.split("_")
    root = (
        {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}[n[0]]
        + 12 * (int(n[-1]) + (1 if name in ("felt", "harp") else 2))
        + ("s" in n)
    )
    keys.setdefault(name, {})[root] = p


@lru_cache(maxsize=96)
def fetch(name, root):
    f = keys[name][root]
    x, sr = sf.read(f, dtype="float32", always_2d=True)
    if x.shape[1] == 1:
        x = np.repeat(x, 2, axis=1)
    x = signal.sosfilt(signal.butter(2, 39, btype="highpass", fs=sr, output="sos").astype("f"), x, axis=0)
    b = np.max(np.abs(x), axis=1)
    on = np.argmax(b > np.max(b) * 0.03)
    x = x[max(0, on - int(0.025 * sr)) :]
    # Balance by the loudest 80 ms of each note.
    n = int(0.08 * sr)
    ref = np.sqrt(np.mean(x[: len(x) // n * n].reshape((-1, n * 2)) ** 2, axis=1)).max()
    x = x / (ref * 2.98)
    return x, sr


def note(r, b, name, t0, n, d, a, pan=0, start=0.012, end=0.31, tune=0, skip=0):
    choices = keys[name]
    root = min(sorted(choices), key=lambda k: abs(n - k))
    speed = 2 ** ((n + tune - root) / 12)
    src, sr = fetch(name, root)
    # Steady-state loop with 360 ms crossfades on sustained voices.
    if name in ("violin", "alto", "cello", "horn"):
        skip = skip + 0.05
        if d * speed + skip > len(src) / sr - 1.41:
            mid, limit = round(sr * 1.71), round(len(src) - 1.45 * sr)
            w = round(sr * 0.36)
            x = src[:limit]
            k = np.linspace(0, pi / 2, w, dtype="f")[:, None]
            while d * speed + skip > len(x) / sr:
                x = np.concatenate(
                    (x[:-w], x[-w:] * np.cos(k) + src[mid : mid + w] * np.sin(k), src[mid + w : limit])
                )
            src = x
    length = min(d, (len(src) / sr - skip) / speed - 0.002)
    if length < 0.02:
        return
    u = time(length)
    wave = warp(src, u * speed + skip, sr / SR)
    if name == "felt":
        wave = filt(wave, 3570)
        wave += filt(wave, 670) * 0.41
    shape = env(u, start, min(end, length * 0.71))
    wave *= shape[:, None]
    r.add(b, t0, wave, a * 1.4, pan, 0.74)


def room(src, sec=3.2, predelay=0.029, tone=5700, seed=9):
    """Randomized early reflections, a diffuse tail with frequency-dependent decay and stereo crossfeed."""
    result = np.zeros_like(src)
    rng = np.random.default_rng(seed)
    for i in range(2):
        u = time(sec)
        x = (rng.normal(0, 1, len(u))).astype("f")
        rise = 1 - np.exp(-u * 29)
        ir = (
            filt(x, tone) * np.exp(-9.61 * u / sec)
            + filt(x, 2173) * np.exp(-6.9 * u / sec)
            + filt(x, 321) * np.exp(-5.14 * u / sec) * 0.64
        )
        ir = filt(ir * rise, 125, "highpass")
        ir /= np.linalg.norm(ir)
        for t, lev in [(0, 0.14), (0.017, 0.22), (0.033, -0.24), (0.051, 0.15), (0.097, -0.09)]:
            ir[count(t + rng.uniform(0, 0.004))] += lev
        a = signal.oaconvolve(src[:, i] * 0.70 + src[:, 1 - i] * 0.30, ir)
        result[count(predelay) :, i] = a[: len(src) - count(predelay)]
    return result


def smooth_ctrl(t, step=1):
    return np.interp(
        t, np.arange(0, t[-1] + step * 2, step), noise(len(np.arange(0, t[-1] + step * 2, step)))
    ).astype("f")


def phase(freq):
    return (np.cumsum(freq, dtype=np.float64) * (tau / SR) % (2 * pi)).astype("f")


def bass(r, b, at, n, d, level, attack=0.08, release=0.45, drive=0.27):
    u = time(d)
    ph = tau * pitch(n) * u
    w = np.sin(ph + 0.1 * np.sin(tau * 1.03 * u))
    w += drive * np.sin(2 * ph + 0.10) + 0.081 * np.sin(ph * 3 + 0.3) + drive * 0.21 * np.sin(ph * 4 - 0.59)
    w *= env(u, attack, release) * (0.78 + 0.22 * np.exp(-u * 0.85))
    r.add(b, at, w, level)


def porcelain(r, b, at, n, d, a, pan=0, color=0.26, drift=0):
    u = time(d)
    f = pitch(n)
    x = zeros(len(u))
    for k, (ratio, gain) in enumerate(
        [
            (1, 0.9),
            (2.001, 0.256),
            (2.768, 0.27),
            (4.084, 0.35),
            (5.326, 0.135),
            (7.671, 0.165),
            (10.78, 0.041),
        ]
    ):
        if ratio * f > 16000:
            continue
        if k > 1:
            gain *= color
        ph = tau * ratio * (f * u + drift * u * u * 0.5)
        w = np.sin(ph + rand.uniform(-0.28, 0.28)) * 0.74 + np.sin(1.00172 * ph) * 0.26
        x += w * gain * np.exp(-u * (3.36 / d) * (1 + k * 0.91))
    x += noise(len(u)) * 0.061 * np.exp(-u * 87)
    x *= env(u, 0.0019, 0.12)
    r.add(b, at, x, a, pan)


def airpad(r, b, at, notes, d, amp, attack, release, drift=1):
    t = time(d)
    w = env(t, attack, release)
    for j, n in enumerate(notes):
        f = pitch(n)
        pos = 0.62 * np.sin(j * 2.4 + 0.27)
        for sign in [-1, 1]:
            p = phase(f * (1 + (0.0017 * smooth_ctrl(t, 0.439) + sign * 0.0022) * drift))
            y = np.sin(p) + 0.2 * np.sin(2 * p + 0.46 * np.sin(t * 0.63)) + 0.128 * np.sin(3 * p + 0.82)
            breathe = 0.81 + 0.18 * np.sin(1.32 * t + rand.random() * tau)
            r.add(b, at, y * breathe * w, amp * 0.49 / np.sqrt(len(notes)), pos + 0.26 * sign)


def impulse(r, b, at, n, a, d=0.49, pan=0):
    t = time(d)
    f = pitch(n)
    x = phase(f * (0.994 + 0.217 * np.exp(-35 * t) + 1.76 * np.exp(-138 * t)))
    w = np.sin(x) + 0.29 * np.sin(2 * x) + 0.097 * np.sin(3 * x)
    w = np.tanh(w * 1.4) * env(t, 0.001, 0.24) * np.exp(-t * 3.91 / d)
    r.add(b, at, w, a, pan)
