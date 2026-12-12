"""Tactile layers and twelve image-controlled partials."""

from math import pi

import numpy as np
from console import TAU, add, ads, band, cos, exp, pitch, rng, sin, smooth, time
from instruments import crack, crystal, mechanism, spray, tick


def friction(at, duration, n, amp=0.042, pan=0, edge=1, cycles=4.13):
    """A ceramic bearing dragged across a rough, grooved surface."""
    t = time(duration)
    x = t / duration
    f = pitch(n)
    bow = band(t, 187, 870)
    grains = band(t, 1100, 5500)
    v = exp(-1.23 * x) * (0.583 + 0.417 * sin(TAU * (cycles * x + 0.33 * sin(1.43 * t))) ** 4)
    p = TAU * t * f + 0.09 * sin(11.3 * t) + 0.033 * bow
    q = sin(1.0017 * p + 0.217 * sin(p * 2.66)) + 0.52 * sin(p * 2.008 + bow * 0.31)
    q += 0.36 * sin(p * 4.31 + grains * 0.165) + 0.25 * sin(p * 7.1)
    voice = (0.44 * q + 0.53 * bow + edge * 0.297 * grains) * v * ads(t, 0.041, 0.137)
    add(at, voice, amp, pan, "air", 0.171, 0.36)


def striate(at, duration, n, amp, pan, delta, ramps=(0.21, 0.38)):
    """A spinning series of parallel striations, a physical comb filter."""
    t = time(duration)
    x = t / duration
    f = pitch(n)
    u = x + np.sin(x * TAU) * 0.027
    vibrato = 0.132 * sin(17 * x) + 0.085 * sin(TAU * 0.31 * t)
    carrier = TAU * t * f + vibrato
    a = np.zeros_like(t)
    for i in range(1, 18):
        lobe = exp(-(((u - (i * 0.059)) / 0.133) ** 2))
        a += sin(carrier * i * (1 + 0.000344 * i) + i * 0.97) * lobe / np.sqrt(i)
    a += 0.23 * sin(2 * carrier + 0.238 * sin(3 * carrier))
    a += 0.12 * sin(carrier)
    env = ads(t, min(duration * 0.34, ramps[0]), min(duration * 0.41, ramps[1]))
    add(at, a * env, amp, pan + delta * smooth(0.0, 1.0, x), "voice", 0.19, 0.429)


def liquid(at, amp=0.051, pan=0.0, heat=0.0):
    t = time(rng.uniform(0.049, 0.224))
    f = rng.uniform(247, 849)
    # Changing pressure alters the modes of a small trapped bubble.
    p = TAU * f * (t - 0.0038 * (1 - exp(-83 * t)))
    x = sin(p + 0.13 * sin(p * 5.39)) + 0.318 * sin(p * 2.43)
    x += band(t, 257, 2047) * 0.38
    env = ads(t, 0.0018, 0.006) * exp(-t * (77 + heat * 23))
    add(at, x * env, amp, pan, "detail", 0.251, 0.359)


def impact_cloud(at=172 / 30):
    """Airborne time dilates. The body of the strike is exactly on the fracture."""
    crack(at, 0.282, 0.04, 1)
    crystal(at + 0.039, 78, 0.153, 2.766, 0.34, 0.44)
    crystal(at + 0.028, 73, 0.137, 2.1, -0.56, 0.33)
    crystal(at + 0.066, 61, 0.141, 3.13, 0.07, 0.381)
    crystal(at + 0.141, 85, 0.079, 2.977, -0.16, 0.37)
    spray(at + 0.004, 1.46, 1041, 0.063, -2.51)
    spray(at + 0.947, 1.6, 322, 0.034, -0.91)
    duration = 2.887
    t = time(duration)
    for p in (-1, 1):
        grit = band(t, 1284, 6991)
        rumble = band(t, 94, 457)
        air = band(t, 537, 719)
        ripple = 0.35 + 0.65 * sin(51 * t**0.69 + 0.4 * p) ** 4
        x = (rumble * 0.62 + air * 0.38 * exp(-t * 0.74) + 0.31 * grit * exp(-2.16 * t)) * ripple
        x *= ads(t, 0.018, 0.579) * exp(-1.58 * t)
        add(at + 0.026, x, 0.133, p * 0.74, "air", 0.71, 0.39)
    # Isolated larger pieces glide past at different depths.
    for frame, n, p in [
        (181, 83, 0.61),
        (189, 78, -0.53),
        (202, 92, 0.72),
        (216, 85, -0.27),
        (231, 87, -0.73),
    ]:
        t = time(0.336)
        q = TAU * pitch(n) * (t + 0.0011 * np.log(np.cosh((t - 0.156) * 29)))
        grain = sin(q + 0.35 * sin(q * 2.78)) + band(t, 1870, 8622) * 0.621
        add(
            frame / 30 - 0.156,
            grain * exp(-(((t - 0.156) / 0.079) ** 2)) * ads(t, 0.031, 0.032),
            0.023,
            -p + (p * 2) * smooth(0.01, 0.32, t),
            "detail",
            0.098,
            0.26,
        )


def melt():
    for sign in [-1, 1]:
        t = time(5.13)
        foam = band(t, 130, 523)
        sand = band(t, 1121, 2676)
        high = band(t, 4161, 11214)
        undulate = 0.47 + 0.47 * sin(4.37 * t + 0.52 * sin(t * 2.136) + sign * 1.14) ** 2
        flux = 0.123 + 0.877 * smooth(0.01, 1.96, t)
        a = foam * 0.91 + 0.494 * sand + 0.141 * high * exp(-t * 0.917)
        add(
            7.676,
            a * ads(t, 1.913, 2.362) * undulate * flux,
            0.076,
            sign * 0.46 + 0.263 * sin(3.16 * t),
            "air",
            0.16,
            0.138,
        )
    for j in range(182):
        u = rng.random()
        amp = 0.016 + 0.046 * rng.random() ** 3
        liquid(
            8.17 + 3.88 * u,
            amp * (0.19 + 0.81 * sin(pi * u)),
            0.76 * sin(u * 13.2) + rng.uniform(-0.22, 0.22),
            u,
        )
    spray(8.04, 1.42, 600, 0.027, 1.51, kind=1)
    mechanism(10.465, 0.046, 0.04, 0.56, 0.32, False)
    striate(10.358, 3.156, 49, 0.072, 0.216, -0.62, (0.94, 0.61))
    friction(10.409, 2.948, 42, 0.075, 0.27, 0.31, 11.4)


def blades():
    # These are the exact equations of the 26 individual cutting planes.
    for i in range(26):
        at = 13.58 + 0.031 * i + 0.0009 * (25 - i) ** 2 * 0.61 - 0.341 + 0.46 * smooth(0, 26, i)
        pan = 0.631 - 1.268 * i / 25
        vel = 0.65 + 0.31 * cos(i * TAU / 7)
        freq = [78, 80, 85, 87, 92, 90, 85, 78][i % 8]
        tick(at, 0.105 * vel, pan, rng.uniform(0.018, 0.074), rng.uniform(3761, 7363))
        crystal(at + 0.0015, freq, 0.031 * vel, 0.131 + i * 0.002, pan, 0.02, 0.48, 0.38)
        if i in (0, 4, 7, 13, 19, 24):
            mechanism(at, 0.071, pan, 1 + i * 0.025, 0.94, False)
    striate(13.524, 1.214, 66, 0.058, 0.79, -1.44)
    striate(14.013, 2.417, 54, 0.087, -0.778, 1.461)
    spray(14.227, 1.755, 239, 0.021, 0, 1)
    # Nodal motion of the individual wafers, suspended together.
    for j in range(19):
        t = time(0.451)
        f = pitch([78, 85, 92, 90, 87][j % 5]) * (1 + 0.003 * rng.normal())
        e = sin(pi * t / t[-1]) ** 2
        x = sin(TAU * t * f + 0.533 * sin(t * TAU * f * 2.019))
        add(14.57 + j * 0.091, e * x, 0.021, rng.uniform(-0.92, 0.92), "glass", 0.06, 0.464)


def induction(at, dur, amp=0.07, pan=0, teeth=17, speed=29, slope=0.331):
    """Magnetic rotor. Blade-passing and bearing frequencies are related."""
    t = time(dur)
    spin = TAU * (speed * t * (0.41 + 0.61 * slope * t / dur) + 0.035 * sin(4.4 * t))
    field = teeth * spin
    hum = sin(field + 0.116 * sin(spin * 3.13)) + 0.46 * sin(field * 2.03 + 0.16 * sin(field))
    bearing = band(t, 93, 710)
    hiss = band(t, 1408, 5216)
    tangential = (0.24 + 0.76 * ((0.5 + 0.5 * sin(field)) ** 3)) * (0.71 + 0.29 * sin(spin + 0.8))
    env = ads(t, min(0.24, dur * 0.19), min(0.313, dur * 0.29))
    sound = (0.47 * hum + (0.74 * bearing + 0.41 * hiss) * tangential) * env
    add(at, sound, amp, pan, "air", 0.122, 0.096)


def pulsewire(at, duration, n, amp, pan):
    t = time(duration)
    f = pitch(n)
    p = TAU * t * f + 0.37 * sin(TAU * t * 5.314)
    x = sin(p + 1.14 * exp(-t * 11) * sin(2.002 * p))
    x += 0.36 * sin(2 * p + sin(p * 1.007)) + band(t, 261, 2316) * 0.156
    a = smooth(0, duration * 0.86, t)
    add(at, x * ads(t, 0.013, 0.137), amp, pan * (1 - 2 * a), "voice", 0.044, 0.169)


def photoscore():
    """An optical instrument reads the light of 12 vertical film strips.

    Brightness excites a short bank of resonators. Amber columns and
    cyan columns play related but different sets of partials.
    """
    data = np.loadtxt("art/light.csv", delimiter=",") / 1000
    index = np.arange(len(data)) / 30
    # frame interval, sensor, fundamentals, level, transient component
    for start, end, channel, notes, amp, diff in [
        (0.42, 5.747, 1, [54, 61, 68, 73, 78, 85], 0.022, 0.31),
        (5.73, 9.892, 0, [50, 54, 61, 66, 73, 80], 0.023, 0.81),
        (10.2, 13.42, 1, [47, 54, 59, 66, 73, 78], 0.021, 0.16),
        (14.21, 17.82, 2, [54, 61, 66, 68, 73, 76], 0.025, 0.31),
        (17.916, 21.65, 0, [61, 68, 73, 80, 82, 85], 0.051, 0.56),
        (21.47, 23.44, 1, [35, 42, 47, 54, 61, 66], 0.031, 0.89),
        (27.21, 30.16, 2, [42, 49, 56, 61, 64, 73], 0.033, 0.43),
        (30.07, 34.84, 2, [49, 56, 61, 66, 68, 78], 0.023, 0.63),
        (37.497, 42.51, 2, [35, 42, 49, 54, 61, 68], 0.049, 0.54),
        (42.176, 46.86, 0, [54, 61, 68, 69, 73, 80], 0.031, 0.77),
        (47.166, 50.83, 2, [49, 54, 61, 69, 73, 76], 0.031, 0.67),
        (49.963, 52.998, 1, [42, 49, 54, 61, 66, 70], 0.046, 0.44),
    ]:
        t = time(end - start)
        env = ads(t, 0.124, 0.121)
        channels = data[:, channel * 12 : channel * 12 + 12].copy()
        shift = np.abs(np.diff(channels, axis=0, prepend=channels[:1]))
        channels = (1 - diff) * channels + diff * shift * 2.73
        lim = max(0.001, np.percentile(channels[(index >= start) & (index <= end)], 96))
        for i, light in enumerate(channels.T):
            n = notes[i % len(notes)] + (12 if i >= 6 else 0)
            f = pitch(n) * (1 + (0.00113 if i % 2 else -0.00104))
            field = np.interp(t + start, index, np.minimum(light / lim, 1.81))
            p = TAU * t * f + 0.171 * sin(TAU * t * 0.619 + i)
            x = sin(p + 0.35 * field * sin(3 * p)) + 0.26 * sin(p * 2.006)
            add(start, x * env * field, amp * 0.696, (i - 5.5) / 6.31, "glass", 0.052, 0.302)
