"""The dense half of the score. Original oscillators, pulse gates and a grain bank."""

from math import pi

import numpy as np
from console import SR, TAU, add, ads, band, cos, exp, filt, pitch, rng, sin, smooth, time
from instruments import crack, crystal, mechanism, pressure, reed, root, spray, tick, veil
from materials import friction, induction, pulsewire, striate
from resonance import cavity, induction_bass, scrape, strike


def electret(at, n, amp, dur, pan, brightness=0.74, echo=0.42):
    """Rubber-edged electronic pluck, lightly unstable pulse width oscillator."""
    f = pitch(n)
    t = time(dur)
    q = TAU * f * t + 0.088 * sin(t * TAU * 3.07) + 0.309 * (1 - exp(-193 * t))
    width = 0.384 + 0.279 * exp(-t * 19.43) + 0.057 * sin(13 * t)
    env = ads(t, 0.00121, 0.022) * exp(-3.187 * t / dur)
    p0 = np.zeros_like(t)
    for i in range(1, min(int(14400 / f), 18)):
        c = (0.28 + 0.72 * brightness**0.41) * (1.82 / (i + 0.45))
        weight = c * np.sin(i * pi * width)
        shape = exp(-(i - 1) * t * (1 + 9.6 * (1 - brightness)) / dur)
        p0 += sin(i * q + (i % 3) * 0.169) * weight * shape
    p0 += band(t, 1749, 7829) * exp(-t * 134) * 0.191
    string = np.tanh(p0 * 1.4) * env
    add(at, string, amp, pan, "voice", 0.137, 0.251)
    if echo:
        add(at + 0.374, filt(string, 2160), amp * 0.447 * echo, -0.51 * pan + 0.24, "voice", 0.057, 0.458)
        add(at + 0.563, filt(string, 1437), amp * 0.26 * echo, -0.73 + pan * 0.11, "voice", 0.174, 0.343)


def contacts(at, vel, pan, tight):
    # The long and short plates are never a loop. Each strike has its
    # own superposition of two dispersed harmonic combs.
    tail = 0.041 + 0.146 * tight
    t = time(tail)
    y = np.zeros_like(t)
    for i, f in enumerate((1503, 2161, 3487, 5733, 6390, 7530, 9118, 10371)):
        x = TAU * t * f * rng.uniform(0.92, 1.14)
        y += sin(x + 0.74 * sin(x * 0.76151) + 0.24 * sin(x * 1.61113)) * rng.uniform(0.14, 0.29)
    wear = band(t, 3443, 11901)
    raw = y * 0.26 + wear * 0.71
    raw = filt(raw, 2530, "high")
    shape = ads(t, 0.00026, 0.008) * exp(-t * (6.52 - 0.86 * tight) / tail)
    add(at, shape * raw, vel, pan, "detail", 0.124, 0.173)
    if tight > 0.68:
        tick(at + 0.013, vel * 0.235, -0.341 * pan, 0.044, 4807)


def bridge_drum(at, vel, pan, dur=0.194):
    t = time(dur)
    spark = band(t, 497, 3926)
    chap = band(t, 1264, 7866)
    breath = spark * exp(-t * 26.1) * (0.24 + 0.76 * sin(402 * t) ** 4)
    breath += chap * (0.32 * exp(-t * 24.3) + 0.32 * exp(-t * 104.32))
    head = sin(TAU * 191.3 * t + 0.728 * (1 - exp(-t * 187))) * exp(-t * 31.4)
    body = np.tanh(breath * 1.738 + head * 0.593)
    add(at, ads(t, 0.00029, 0.023) * body, vel, pan, "body", 0.211, 0.117)
    strike(at + 0.009, vel * 0.674, -pan, 0.916, dur)


def cascade(at, duration, n, amp, reverse=False):
    """Subdivide and scatter a single struck sheet, then tune its partials.

    The source is physically short. A 60 ms Hann window is one grain.
    Earlier and later positions in the source have different spectra.
    """
    t = time(0.712)
    ph = TAU * t * pitch(n)
    source = np.zeros_like(t)
    for i, r in enumerate((1, 2.012, 2.709, 3.802, 4.64, 6.113, 8.171, 9.092, 12.662)):
        source += (
            sin(r * ph + np.sin(1.62 * ph) * exp(-t * 13) * 0.87)
            * exp(-t * (1.942 + i * 1.27))
            / (1 + i * 0.61)
        )
    source += band(t, 1729, 6239) * exp(-t * 11.634)
    a = np.arange(len(t))
    points = round(duration * 183)
    for i in range(points):
        u = (i + rng.random()) / points
        size = rng.uniform(0.013, 0.094)
        rate = rng.choice([0.5, 0.75, 1, 1.5, 2, 3], p=[0.06, 0.08, 0.32, 0.14, 0.33, 0.07])
        rate *= rng.uniform(0.967, 1.034)
        x = (1 - u) if reverse else u
        offset = (x * 0.352 + rng.random() * 0.11) * SR
        window = np.arange(round(size * SR))
        pos = window * rate + offset
        grain = np.interp(pos, a, source) * np.hanning(len(window))
        pan = 0.716 * sin(TAU * u * 1.78) + rng.uniform(-0.314, 0.314)
        strength = sin(pi * u) ** 0.59 * rng.uniform(0.33, 1)
        add(at + duration * u, grain, amp * strength, pan, "glass", 0.071, 0.382)


def ratchet(at, dur, teeth, amp, pan=0.0, skew=1):
    for i in range(teeth):
        u = i / teeth
        offset = dur * (u**skew)
        v = sin(pi * (u + 0.02)) ** 0.523 * rng.uniform(0.59, 1.25)
        contacts(at + offset, amp * v, pan + 0.32 * cos(pi * u), rng.uniform(0.012, 0.265))
        if i % 4 == 0:
            tick(at + offset + 0.003, amp * 0.62, pan, 0.016, rng.uniform(2112, 5793))


def acceleration():
    # The first transfer at 29.8 seconds is made from the same bar as
    # the first stroke, now atomized, staggered and tuned.
    cascade(29.336, 1.392, 61, 0.033, True)
    induction_bass(29.746, 30, 0.449, 0.196, 0.616)
    pressure(29.921, 30, 0.28, 0.544, 0.36)
    strike(30.065, 0.106, -0.341, 0.913, 0.182)
    root(29.766, 30, 2.409, 0.218, 0.153, 0.761, 0.718)
    friction(30.147, 1.217, 42, 0.097, 0.326, 0.948, 16.6)
    pulsewire(30.533, 0.812, 66, 0.081, -0.82)
    pulsewire(30.79, 0.615, 78, 0.058, 0.86)
    striate(30.421, 0.933, 42, 0.071, -0.68, 1.34)
    # Suspended processor. A change in depth, then the pulse opens up.
    veil(29.96, 3.719, [42, 49, 54, 61, 66], 0.106, 1.56, 0.916, 0.46)
    cavity(30.354, 3.196, [30, 42, 49, 54, 61, 68], 0.059, 0.928, 1.26, 0.593, 0.863, -0.53, 0.41)
    strike(31.337, 0.199, -0.184, 0.732, 0.346)
    pressure(31.367, 30, 0.278, 0.644, 0.216)
    induction_bass(31.41, 30, 0.489, 0.185, 0.21)
    crystal(31.476, 78, 0.137, 3.04, 0.429, 0.337, 0.751, 0.731)
    crystal(31.541, 85, 0.093, 1.39, -0.618, 0.143, 0.782, 0.536)
    root(31.446, 42, 1.773, 0.116, 0.104, 0.73, 0.719)
    root(32.526, 33, 1.813, 0.164, 0.49, 0.549, 0.531)
    for i, n in enumerate([54, 61, 68, 69, 73]):
        at = [31.69, 32.067, 32.428, 32.912, 33.256][i]
        reed(at, n, 0.102, 1.163, 0.54 * sin(i * 1.9), 0.39, 0.419)
    for i, at in enumerate([32.207, 32.339, 32.571, 32.828, 33.073, 33.298, 33.547]):
        pan = sin(i * 2.59) * 0.71
        scrape(at - 0.08, 0.093, 0.039 + (0.042 if i % 3 == 0 else 0.015), pan, 1.41 - 0.08 * i)
        mechanism(at, 0.082, pan, 0.694 + 0.13 * i, 0.33)
    cavity(32.168, 2.95, [45, 52, 57, 61, 68], 0.043, 0.996, 0.918, 0.61, 0.732, 0.42, 1)
    # Asynchronous landings of ceramic, interposer, HBM and bezel.
    for i, (frame, tone, vel) in enumerate(
        [
            (1017, 1.07, 0.147),
            (1019, 0.81, 0.113),
            (1023, 0.94, 0.169),
            (1028, 0.82, 0.199),
            (1030, 1.41, 0.125),
            (1034, 0.583, 0.29),
            (1037, 1.16, 0.127),
            (1047, 0.67, 0.249),
            (1057, 1.27, 0.157),
            (1062, 0.83, 0.164),
            (1069, 0.77, 0.218),
            (1072, 1.4, 0.138),
            (1080, 0.911, 0.23),
            (1086, 1.036, 0.183),
            (1090, 0.63, 0.331),
        ]
    ):
        at = frame / 30
        p = 0.52 * sin(i * 2.613)
        strike(at, vel, p, tone, 0.162 + 0.04 * (i % 4))
        mechanism(at + 0.004, vel * 0.74, p, tone, 0.41)
        if i in (1, 3, 6, 9, 13):
            scrape(at - 0.11, 0.114, vel * 0.711, -p, tone)
    # Copper pipes, banks of fins and two eleven-bladed air movers.
    ratchet(34.646, 0.692, 27, 0.115, -0.361, 0.834)
    ratchet(35.399, 0.514, 43, 0.155, 0.326, 1.32)
    induction(35.682, 2.716, 0.069, -0.68, 11, 16, 1.81)
    induction(35.713, 2.433, 0.058, 0.73, 11, 19, 1.47)
    root(34.179, 26, 1.439, 0.184, 0.087, 0.316, 0.86)
    root(35.604, 37, 0.646, 0.201, 0.073, 0.131, 0.68)
    for i, at in enumerate([33.912, 34.476, 34.966, 35.641, 36.321]):
        f = [33, 26, 38, 37, 30][i]
        pressure(at, f, 0.257 + (0.107 if i == 4 else 0), 0.616, 0.51)
        induction_bass(at, f, 0.561, 0.164, 0.72)
    cavity(33.867, 2.463, [38, 45, 54, 57, 61], 0.049, 0.611, 0.733, 0.773, 0.813, 0.13, -1, 0.331)
    electret(34.47, 54, 0.144, 0.843, -0.11, 0.31, 0.64)
    electret(34.829, 61, 0.117, 0.467, 0.435, 0.46, 0.83)
    electret(35.211, 69, 0.116, 0.543, -0.391, 0.663, 0.184)
    electret(35.534, 73, 0.117, 0.683, 0.591, 0.729, 0.47)
    striate(35.709, 0.716, 54, 0.037, 0.393, -0.836, (0.11, 0.16))
    crystal(36.351, 85, 0.143, 1.615, -0.128, 0.184, 0.836)
    cavity(36.211, 2.682, [42, 49, 54, 56, 61], 0.047, 0.468, 0.586, 0.792, 0.837, 1.211, 1, 0.191)
    root(36.301, 30, 1.112, 0.203, 0.061, 0.328, 0.761, pulse=0.124)
    cascade(36.945, 1.729, 66, 0.031)
    # Spatial repetition. Every notated pulse has a different shape.
    sync = [
        (37.32, 42, 0.37),
        (37.734, 30, 0.32),
        (38.113, 37, 0.45),
        (38.673, 42, 0.34),
        (38.993, 35, 0.517),
        (39.468, 47, 0.286),
        (39.809, 35, 0.467),
        (40.444, 38, 0.38),
        (40.814, 26, 0.266),
        (41.137, 33, 0.364),
        (41.689, 37, 0.277),
    ]
    for i, (at, n, d) in enumerate(sync):
        induction_bass(at, n, d, 0.234, 0.676 + 0.17 * cos(i))
        if i in (0, 1, 3, 4, 6, 7, 9):
            pressure(at, n if n < 39 else n - 12, 0.296, d + 0.123, 0.43)
        if i in (2, 5, 8):
            bridge_drum(at, 0.156, 0.31 * sin(i * 2))
    for i, n in enumerate([54, 61, 68, 69, 73, 80, 78, 61, 66, 71, 73, 78, 76, 73, 69]):
        at = [
            37.236,
            37.49,
            37.876,
            38.126,
            38.503,
            38.716,
            38.968,
            39.33,
            39.72,
            39.869,
            40.124,
            40.446,
            40.812,
            41.121,
            41.626,
        ][i]
        electret(at, n, 0.131 if i % 4 == 0 else 0.094, 0.593, 0.692 * sin(i * 1.87), 0.661, 0.63)
        contacts(at + 0.001, 0.08, 0.62 * cos(i * 2.77), 0.378)
    veil(37.134, 3.178, [35, 42, 54, 59, 61, 66], 0.104, 1.14, 0.633, 0.861)
    cavity(38.171, 2.254, [35, 47, 54, 61, 66], 0.039, 0.888, 0.691, 0.887, 0.662, -1.219, 2, 0.387)
    cavity(39.758, 2.713, [38, 45, 52, 57, 61], 0.051, 0.646, 0.83, 0.681, 0.761, 1.16, 1, 0.114)
    ratchet(38.253, 0.589, 16, 0.101, 0.352, 0.82)
    ratchet(39.399, 0.431, 11, 0.113, -0.633, 0.92)
    # Electrical strobes and chattering rails are calculated at the
    # actual separations of the front panels of the machine room.
    for i in range(18):
        at = 39.882 + 1.871 * ((i / 18) ** 0.741)
        pan = 0.72 * (-1) ** i
        contacts(at, 0.114, pan, rng.uniform(0.046, 0.49))
        tick(at + 0.012, 0.077, -pan, 0.026, 5252 + i * 111)
        if i % 3 == 0:
            mechanism(at, 0.078, pan, 1.06 + i * 0.074, 0.61, False)
    for i, at in enumerate((39.712, 40.036, 40.42, 41.143, 41.736)):
        pulsewire(at - 0.154, 0.417, (66, 73, 78, 80, 85)[i], 0.085, 0.952 * (-1) ** i)
        scrape(at - 0.114, 0.173, 0.126, 0.63 * (-1) ** i, 1.347 - 0.125 * i)
    bridge_drum(40.453, 0.269, -0.126, 0.317)
    bridge_drum(41.169, 0.219, 0.214, 0.271)
    induction(40.137, 1.913, 0.081, -0.279, 16, 24, 1.376)
    spray(41.27, 1.035, 354, 0.049, 1.074, 1)
    cascade(41.158, 1.172, 78, 0.039, True)


def thought():
    # The signal crosses the camera plane. A narrow, isolated event is
    # followed by the renewal of the five-note motif at double density.
    root(41.709, 37, 0.584, 0.149, 0.067, 0.185, 0.481)
    pressure(42.061, 37, 0.24, 0.577, 0.134)
    crystal(42.288, 97, 0.083, 1.312, 0.342, 0.196, 0.91)
    ratchet(42.185, 0.306, 17, 0.099, -0.229, 1.34)
    tick(42.437, 0.151, 0.088, 0.026, 7328)
    cavity(42.378, 2.361, [42, 49, 54, 61, 69], 0.057, 0.274, 0.729, 0.461, 0.779, -0.81, 2, 0.466)
    cavity(44.227, 2.472, [38, 45, 54, 57, 64], 0.069, 0.444, 0.747, 0.667, 0.707, 0.32, -1, 0.41)
    cavity(46.118, 2.286, [35, 42, 52, 59, 66], 0.052, 0.481, 0.562, 0.841, 0.72, 0.228, 1, 0.37)
    # Two voices in contrary motion. A cycle lasts 3, 3, 2 eighths.
    # The second occurrence skips attacks to expose the network sound.
    line1 = [
        (54, 61, 68, 69, 73, 68, 66, 61),
        (50, 57, 64, 66, 69, 73, 76, 69),
        (47, 54, 61, 64, 66, 68, 73, 76),
        (49, 56, 61, 65, 68, 73, 76, 80),
    ]
    line2 = [(90, 85, 81, 80, 78), (85, 81, 78, 76, 73), (83, 78, 76, 73, 71), (80, 77, 73, 68, 65)]
    for bar, start in enumerate((42.501, 44.501, 46.501, 48.501)):
        for i, (f, n) in enumerate(zip((0, 3, 5, 6, 9, 11, 14, 15), line1[bar])):
            at = start + f * 0.125
            if bar == 2 and i in (4, 6, 7):
                continue
            if bar == 3 and i in (1, 5):
                continue
            p = 0.54 * sin(bar * 4.11 + i * 2.66)
            importance = 1.16 if i in (0, 3, 6) else 0.747
            electret(at, n, 0.139 * importance, 0.447 if i % 3 == 1 else 0.581, p, 0.57 + 0.13 * bar, 0.422)
            if (i + bar) % 3 != 1:
                contacts(at, 0.113 * importance, -p, 0.283 + 0.2 * sin(i))
        for i, n in enumerate(line2[bar]):
            at = start + (0.251, 0.622, 0.997, 1.496, 1.753)[i]
            if bar == 2 and i >= 2:
                continue
            reed(at, n, 0.079 if i % 2 else 0.071, 0.747, -0.64 * cos(i * 1.32 + bar * 2.12), 0.291, 0.48)
        if bar < 3:
            for k in range(14):
                if k in (1, 6, 10) or (bar == 2 and k > 6):
                    continue
                p = 0.63 * sin(k + 4 * bar)
                vel = 0.027 + 0.053 * (0.5 + 0.5 * cos(k * 4.15)) ** 1.9
                contacts(
                    start + 0.126 * k + 0.056 + rng.uniform(-0.006, 0.006), vel, p, rng.uniform(0.01, 0.32)
                )
    # Low rhythmic counterpoint. Leave space between membranes.
    pattern = [
        (42.495, 30, 0.409),
        (42.882, 42, 0.209),
        (43.246, 37, 0.471),
        (43.865, 30, 0.305),
        (44.111, 37, 0.317),
        (44.494, 26, 0.724),
        (45.249, 38, 0.461),
        (45.753, 33, 0.346),
        (46.007, 33, 0.206),
        (46.491, 35, 0.567),
        (47.115, 42, 0.417),
        (47.638, 35, 0.31),
        (48.491, 37, 0.474),
        (49.118, 32, 0.388),
        (49.496, 37, 0.363),
        (49.757, 37, 0.36),
    ]
    for i, (at, n, dur) in enumerate(pattern):
        if i not in (1, 4, 8, 10, 14):
            pressure(at, n if n < 38 else 30, 0.319, dur + 0.153, 0.348 + 0.127 * cos(i * 0.59))
        induction_bass(at, n, dur, 0.219, 0.672 + 0.317 * cos(i * 2.71))
    for i, at in enumerate((43.496, 45.473, 46.366, 47.231, 48.879, 49.503)):
        bridge_drum(at, 0.219 if i % 2 == 0 else 0.164, -0.33 * cos(1.241 * i), 0.177 + 0.077 * sin(i) ** 2)
    root(42.55, 30, 1.732, 0.121, 0.105, 0.339, 0.531, pulse=0.34)
    root(44.501, 26, 1.886, 0.157, 0.097, 0.262, 0.627, pulse=0.38)
    root(46.433, 35, 1.286, 0.152, 0.131, 0.331, 0.34, pulse=0.19)
    root(48.311, 37, 1.859, 0.174, 0.214, 0.236, 0.557, pulse=0.276)
    striate(43.15, 1.654, 66, 0.042, -0.833, 1.653)
    cascade(43.57, 1.448, 78, 0.041)
    pulsewire(44.302, 0.801, 78, 0.062, -0.93)
    induction(44.816, 1.371, 0.036, -0.46, 18, 36, 0.724)
    spray(45.419, 1.442, 507, 0.024, -0.834, 1)
    # The knot and the two circles move in counter-rotation.
    cascade(45.462, 1.453, 69, 0.032, True)
    crystal(46.192, 90, 0.098, 1.829, 0.242, 0.218, 0.914, 0.478)
    veil(45.839, 2.478, [47, 54, 61, 64, 71, 76], 0.12, 0.816, 0.922, 0.738)
    # Break the bar but keep each pulse on the two rings of activations.
    spray(46.809, 0.749, 482, 0.031, 1.653)
    crack(47.197, 0.153, 0.317, 0.23)
    scrape(47.128, 0.119, 0.136, -0.24, 1.32)
    for i in range(8):
        at = 47.04 + (0.5 + i * 0.5) / 1.69
        p = (-1) ** (i + 1) * 0.467
        if i % 2 == 0:
            crystal(at, [73, 76, 78, 80][i // 2], 0.104, 0.84, p, 0.075, 0.913, 0.456)
        pulsewire(at - 0.017, 0.298, 61 + (12 if i % 2 else 0), 0.084, p)
        tick(at, 0.112, -p, 0.027, rng.uniform(5378, 8674))
    cavity(47.661, 2.239, [37, 44, 53, 56, 61], 0.054, 0.738, 0.731, 0.77, 0.928, 0.487, -1, 0.12)
    ratchet(48.011, 0.343, 11, 0.094, 0.617, 1.64)
    ratchet(48.811, 0.674, 20, 0.103, -0.571, 0.92)
    # A major third resolves the small semitone friction of the first
    # figure. The bowed modes approach integer ratios over three voices.
    veil(49.011, 3.937, [37, 49, 54, 61, 66, 68, 73], 0.147, 0.928, 0.37, 0.693, [0, 0, 0, 0, 0, 2, 0])
    cavity(49.36, 3.643, [30, 42, 49, 61, 66, 70], 0.071, 1.23, 0.329, 0.87, 0.796, 0.228, 1)
    cavity(50.572, 2.477, [54, 61, 66, 70, 73, 80], 0.047, 1.12, 0.403, 0.776, 0.855, -0.306, 2)
    root(50.103, 30, 2.986, 0.241, 0.256, 0.163, 0.803)
    pressure(50.179, 30, 0.359, 0.952, 0.37)
    induction_bass(50.181, 30, 0.98, 0.243, 0.34)
    crystal(50.173, 78, 0.179, 2.986, -0.377, 0.374, 0.978, 0.604)
    crystal(50.326, 85, 0.112, 2.798, 0.579, 0.301, 0.995, 0.712)
    for i, (at, n) in enumerate([(50.541, 54), (50.881, 61), (51.291, 68), (51.578, 70), (52.069, 73)]):
        reed(at, n, 0.136, 1.438, 0.481 * cos(i * 2.13), 0.44, 0.49)
    # The return of the actual grain, and its original crack.
    for at in (50.743, 51.573, 52.227):
        pressure(at, 30, 0.259, 0.59, 0.344)
        strike(at, 0.139, 0.152, 0.694, 0.361)
    spray(49.811, 1.603, 763, 0.029, -0.711, 1)
    striate(50.277, 1.56, 54, 0.073, -0.729, 1.403)
    cascade(50.47, 1.756, 78, 0.051, True)
    friction(50.989, 1.187, 66, 0.087, 0.145, 1.177, 5.012)
    crack(51.857, 0.14, -0.243, 0.163)
    crack(52.16, 0.21, 0.176, 0.219)
    ratchet(52.121, 0.593, 21, 0.168, -0.408, 0.704)
    # At grazing incidence, collapse wide resonances into a single line.
    t = time(0.924)
    f = pitch(54)
    p = TAU * t * f
    zone = smooth(0.18, 0.749, t)
    noise = band(t, 442, 4615) * 0.421
    resonator = sin(p + (0.453 * noise) * (1 - zone)) + 0.36 * sin(2 * p + 0.433)
    exhale = np.tanh((noise * 1.63 + sin(3 * p) * 0.218) * 1.266)
    env = smooth(0, 0.344, t)
    y = env * ((1 - zone) * exhale + zone * resonator)
    add(52.107, y, 0.236, 0, "voice", 0.036, 0.068)
    crystal(52.392, 90, 0.168, 0.91, -0.17, 0.327, 1, 0.407)
    tick(52.824, 0.177, 0, 0.042, 7769)
    induction_bass(52.56, 30, 0.536, 0.214, 0.501)
    pressure(52.782, 42, 0.227, 0.458, 0.342)
