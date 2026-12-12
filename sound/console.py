"""Small offline stereo console and acoustic spaces. All time values are seconds."""

import os
from math import pi
from pathlib import Path

import numpy as np
from scipy import ndimage, signal
from scipy.io.wavfile import write

SR = 48000
END = 53 * SR
SIZE = 60 * SR
TAU = 2 * pi
rng = np.random.default_rng(2249753)
sin, cos, exp = np.sin, np.cos, np.exp
BUS = {
    name: np.zeros((SIZE, 2), dtype=np.float32)
    for name in ("root", "harmony", "voice", "glass", "body", "detail", "air", "early", "late")
}


def time(length):
    return np.arange(round(length * SR), dtype=float) / SR


def pitch(n):
    return 440 * 2 ** ((n - 69) / 12)


def smooth(a, b, x):
    v = np.clip((x - a) / (b - a), 0, 1)
    return v * v * (3 - 2 * v)


def curve(x, *keys):
    points, values = zip(*keys)
    return np.interp(x, points, values)


def ads(t, attack, release):
    return smooth(0, attack, t) * smooth(t[-1], t[-1] - release, t)


def rms(x):
    return np.sqrt(np.mean(x * x) + 1e-17)


def unit(x):
    return x / (np.abs(x).max() + 1e-9)


def filt(x, f, kind="low", order=2):
    return signal.sosfilt(signal.butter(order, f, btype=kind, fs=SR, output="sos"), x, axis=0)


def band(t, low, high):
    a = filt(rng.normal(size=len(t)), [low, high], "band")
    return a / rms(a) * 0.395


def place(x, p):
    """Equal power panning. Small mineral sounds also use interaural delays."""
    p = np.clip(p, -1, 1)
    if x.ndim == 2:
        return x * np.sqrt(np.stack((1 - p, 1 + p), axis=-1))
    out = np.column_stack((x * np.sqrt(0.5 - 0.5 * p), x * np.sqrt(0.5 + 0.5 * p)))
    if np.ndim(p) == 0 and abs(p) > 0.08:
        delay = round(abs(p) * 19)
        channel = int(p < 0)
        if delay and delay < len(out):
            out[delay:, channel] = out[:-delay, channel]
            out[:delay, channel] = 0
    return out


def add(at, sound, amp=1, pan=0, bus="detail", early=0.08, late=0.11):
    """Send one sound to its dry bus and to the two shared acoustic spaces."""
    start = round(at * SR)
    if start >= END:
        return
    out = place(sound, pan) * amp
    stop = min(start + len(out), SIZE)
    if stop <= 0:
        return
    out = out[max(0, -start) : stop - start].astype("f")
    sl = slice(max(0, start), stop)
    BUS[bus][sl] += out
    if early:
        BUS["early"][sl] += early * out
    if late:
        BUS["late"][sl] += late * out


def chamber(wet, rt, delay, spread, cutoff):
    """Sparse early reflections plus a frequency-dependent diffuse tail."""
    t = time(rt)
    out = np.zeros_like(wet)
    for c in range(2):
        seed = 40 + int(rt * 500) + c
        r = np.random.default_rng(seed)
        ir = np.zeros_like(t)
        t0 = delay + 0.0028 * c
        for i in range(26):
            p = round((t0 + (0.0029 + 0.00017 * c) * (i**1.05) + r.uniform(0, 0.0016)) * SR)
            ir[p] += r.choice((-1, 1)) * 0.38 * np.exp(-i * 0.102)
        hit = r.random(len(t)) < np.minimum(0.867, 0.006 + 12 * t**1.86)
        buf = r.normal(size=len(t)) * hit
        env = smooth(t0, t0 + 0.063, t)
        for j, (low, h, k) in enumerate([(131, 680, 1), (640, 2950, 0.87), (2780, cutoff, 0.57)]):
            a = filt(buf, [low, h], "band", 2) * env * exp(-6.91 * t / (rt * k))
            ir += a * ((0.89 if j == 0 else 0.971) / (np.linalg.norm(a) + 1e-9))
        ir = filt(ir, [105, cutoff], "band")
        ir = (ir / (np.linalg.norm(ir) + 1e-7)).astype("f")
        x = wet[:, c] * (1 - spread) + wet[:, 1 - c] * spread
        out[:, c] = signal.oaconvolve(x, ir)[:SIZE]
    return out


def save(name, x):
    path = Path("build") / (name + ".wav")
    write(path, SR, x.astype("f"))


def ride(values):
    """Cosine fader automation, evaluated once per sample."""
    previous = 0
    value = values[0][1]
    out = np.empty(SIZE)
    for at, target in values:
        pos = round(at * SR)
        if pos > previous:
            w = 0.5 - 0.5 * cos(pi * np.arange(pos - previous) / (pos - previous))
            out[previous:pos] = value + (target - value) * w
        previous = pos
        value = target
    out[previous:] = value
    return out


def bus_master(stems=False):
    """A light touch on the mix bus. Keep stereo action off the sub channel."""
    mix = np.zeros((SIZE, 2))
    levels = dict(root=0.881, harmony=0.938, voice=0.789, glass=0.716, body=1.08, detail=1.431, air=1.212)
    levels.update({k: float(os.environ.get("MIX_" + k.upper(), v)) for k, v in levels.items()})
    for key, gain in levels.items():
        x = BUS[key] * gain
        if stems:
            save("stem-" + key, x)
        mix += x
    a = chamber(BUS["early"], 0.655, 0.008, 0.182, 13900)
    b = chamber(BUS["late"], 4.23, 0.037, 0.316, 9980)
    reflections = (a * 0.456 + b * 0.408) * float(os.environ.get("MIX_SPACE", 1))
    if stems:
        save("stem-space", reflections)
    mix += reflections
    mix = filt(mix, 24, "high", 3)
    mid = (mix[:, 0] + mix[:, 1]) * 0.5
    side = filt((mix[:, 0] - mix[:, 1]) * 0.5, 115, "high")
    width = ride(
        [
            (0, 0.76),
            (3.44, 1.24),
            (5.63, 0.776),
            (5.834, 1.54),
            (8.81, 1.27),
            (10.51, 1.13),
            (13.54, 0.87),
            (14.82, 1.51),
            (17.89, 1.143),
            (21.43, 1.04),
            (22.21, 1.274),
            (24.483, 0.94),
            (27.64, 1.23),
            (30.11, 1.34),
            (31.694, 1.02),
            (33.421, 1.47),
            (34.743, 1.19),
            (36.34, 1.13),
            (39.243, 1.333),
            (40.428, 1.46),
            (42.361, 0.811),
            (43.57, 1.33),
            (46.08, 1.29),
            (47.724, 0.982),
            (49.769, 1.217),
            (51.632, 1.39),
            (52.417, 1.48),
            (52.945, 0.08),
        ]
    )
    side *= width
    mix = np.column_stack((mid + side, mid - side))
    # Gentle tilt and ultrasonic rolloff.
    mix = filt(mix, 19800, "low", 3)
    mix -= filt(mix, [236, 414], "band", 2) * 0.087
    mix += 0.497 * filt(mix, 2914, "high", 1) + 0.213 * filt(mix, 8930, "high", 1)
    # Local space is carved around physical events rather than forcing
    # every section to a common loudness.
    automation = ride(
        [
            (0, -4.6),
            (1.6, -2.72),
            (2.8, -1.91),
            (4.547, -3.7),
            (5.19, -0.14),
            (5.679, -6.09),
            (5.734, 0.83),
            (6.33, 0.31),
            (7.46, -1.9),
            (8.73, -2.8),
            (9.7, -1.14),
            (10.492, -0.08),
            (11.821, -1.95),
            (13.238, -2.4),
            (13.584, 0.41),
            (14.17, 0.13),
            (15.13, -2.6),
            (15.879, -1.28),
            (16.949, -3.4),
            (17.79, -3.73),
            (18.77, -1.1),
            (19.57, -1.71),
            (21.14, -2.11),
            (21.68, 0.74),
            (22.98, 1.02),
            (23.26, -0.3),
            (23.73, -4.21),
            (24.202, -1.63),
            (25.438, 0.54),
            (25.928, -1.46),
            (27.685, 0.442),
            (28.63, 0.51),
            (29.481, -1.3),
            (30.198, 0.61),
            (31.569, 0.882),
            (32.56, -2.56),
            (33.518, -3.24),
            (34.098, -0.42),
            (34.452, 0.259),
            (35.226, -1.087),
            (36.326, 1.039),
            (36.982, -0.629),
            (37.661, -0.148),
            (38.33, 0.521),
            (39.319, -0.723),
            (40.451, 0.951),
            (41.394, 0.35),
            (42.212, -1.4),
            (42.443, -6.21),
            (42.532, 0.451),
            (43.378, 0.82),
            (45.668, 0.19),
            (46.61, 0.688),
            (47.716, -2.17),
            (48.189, -1.26),
            (49.077, 0.616),
            (49.941, -0.042),
            (50.511, 0.312),
            (51.483, 0.19),
            (52.343, 0.949),
            (52.80, 0.531),
            (53, -0.08),
        ]
    )
    mix *= (10.0 ** (automation / 20))[:, None]
    # Slow shared gain riding, no independent L/R dynamics.
    scalar = np.sqrt(np.maximum(1e-16, ndimage.uniform_filter1d(np.mean(mix**2, axis=1), int(0.14 * SR))))
    curve_gain = 1 / np.sqrt(1 + 0.51 * (scalar / 0.237) ** 1.67)
    mix *= curve_gain[:, None]
    # Catch only transient peaks here. The delivery stage sets loudness
    # in a separate pass after listening and checking intersample peaks.
    gain = float(os.environ.get("MIX_TRIM", "1.773"))
    mix *= gain
    peaks = np.max(np.abs(mix), axis=1)
    env = ndimage.maximum_filter1d(peaks, int(0.043 * SR), origin=-int(0.009 * SR))
    reduction = np.maximum(1, env / 0.80)
    reduction = ndimage.uniform_filter1d(reduction, int(0.017 * SR))
    result = mix / reduction[:, None]
    result = np.tanh(result * 0.493) / 0.493
    # The last sounding frame is 1589. No ambience survives the cut.
    result[END - 960 : END] *= smooth(0, 1, np.arange(960)[::-1] / 959)[:, None]
    result[END:] = 0
    save("print", result)

    def db(x):
        return 20 * np.log10(np.abs(x) + 1e-10)

    print(f"Peak {db(abs(result).max()):.2f} dBFS, {db(rms(result[:END])):.2f} dB RMS")
    for start, end in [
        (0, 5.733),
        (5.733, 8),
        (8, 13.5),
        (13.5, 18),
        (18, 21.5),
        (21.5, 24),
        (24, 27.5),
        (27.5, 30.5),
        (30.5, 34),
        (34, 37),
        (37, 42),
        (42, 46),
        (46, 49.6),
        (49.6, 53),
    ]:
        a = slice(round(start * SR), round(end * SR))
        x = result[a]
        levels = " ".join(f"{db(rms(BUS[k][a])):4.0f}" for k in BUS)
        print(f"{start:5.2f} {db(rms(x)):6.1f} rms {db(x.max()):5.1f} peak    {levels}")
