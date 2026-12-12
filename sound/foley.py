"""Close, middle and room microphones, modelled individually on the score clock."""

import numpy as np
from math import pi
from scipy import signal, ndimage
from studio import (
    Reel,
    SR,
    env,
    filt,
    impulse,
    noise,
    normalize,
    phase,
    pitch,
    porcelain,
    rand,
    rms,
    room,
    smooth_ctrl,
    tau,
    time,
    zeros,
)

r = Reel("objects", "current", "air", "field")


def grit(at, d, amp, low, hi, pan=0, att=0.08, rel=0.25, mod=None, bus="air"):
    t = time(d)
    x = filt(noise(len(t)), [low, hi], "bandpass", 3)
    x /= rms(x) + 1e-7
    y = x * env(t, att, rel)
    if mod is not None:
        y *= mod(t)
    r.add(bus, at, y, amp, pan)


def latch(at, hz, amt, d=0.185, pan=0, metal=0.5):
    u = time(d)
    attack = env(u, 0.00029, 0.0102)
    x = zeros(len(u))
    for i, k in enumerate([0.51, 1, 1.483, 2.68, 3.91, 5.12, 7.3, 9.8]):
        freq = k * hz * rand.uniform(0.993, 1.007)
        if freq > 16000:
            continue
        sig = np.sin(tau * freq * u + rand.random() * 0.8)
        sig *= np.exp(-u * (5 + 0.41 * i) * rand.uniform(0.73, 1.54) / d)
        x += sig * (metal ** (0.56 * i)) * rand.uniform(0.53, 1.24)
    x += filt(noise(len(u)), [1580, 12730], "bandpass") * np.exp(-u * 435) * 2
    x += noise(len(u)) * 0.7 * np.exp(-u * 112)
    x = normalize(x * attack)
    r.add("objects", at, x, amt, pan)


def metal(at, f, amp, pan=0, thud=0.4):
    for offset, mul, d, gain in [
        (0, 1, 0.096, 1),
        (0.012, 1.95, 0.061, 0.51),
        (0.034, 0.785, 0.35, 0.65),
        (0.071, 1.63, 0.157, 0.338),
    ]:
        latch(at + offset * rand.uniform(0.94, 1.07), f * mul, amp * gain, d, pan, 0.86)
    impulse(r, "objects", at + 0.002, 33, amp * thud, 0.34, pan * 0.49)


def shaft(at, d, n0, n1, amp, pan, blade=7, a=0.28, e=0.42, shut=False):
    t = time(d)
    z = np.clip((t / d - 0.06) * 1.14, 0, 1)
    z = z * z * (3 - 2 * z)
    fr = n0 + (n1 - n0) * z
    fr *= 1 + smooth_ctrl(t, 0.194) * 0.0061
    ph = phase(fr)
    bladephase = ph * blade
    y = np.sin(ph) * 0.33 + 0.54 * np.sin(ph * 2) + 0.28 * np.sin(ph * 4 + 0.22)
    for k in (1, 2, 3, 4, 6, 9):
        y += (0.42 / (k**1.22)) * np.sin(k * bladephase + np.sin(ph) * k * 0.126 + 0.22 * k)
    gain = env(t, a, e)
    if shut:
        gain *= np.clip((d - 0.042 - t) * 21, 0, 1)
    air = filt(noise(len(t)), [207, 2311], "bandpass")
    air += filt(noise(len(t)), [92, 521], "bandpass") * 2.1
    y += air * (
        1.31 + 0.27 * np.sin(bladephase * 0.99) + 0.2 * np.cos(ph * 0.51) + 0.22 * smooth_ctrl(t, 0.16)
    )
    r.add("air", at, gain * y, amp, pan)


def brush(at, d, base, harm, a, pan=0, reverse=False, tilt=1):
    t = time(d)
    m = env(t, min(0.21 * d, 0.047), d * 0.61)
    freq = base * (1 + tilt * 0.028 * np.sin(t * pi / d) + 0.006 * smooth_ctrl(t, 0.047))
    ph = phase(freq)
    k = np.sin(ph + (0.69 + 0.22 * np.sin(27 * t)) * np.sin(ph * harm) + 0.24 * np.sin(ph * 4.7))
    k += 0.19 * np.sin(ph * 2.02) + 0.13 * np.sin(ph * 5.02)
    # A contact microphone behind glass. Aperiodic bands carry the attack,
    # leaving only the lowest mode when the excitation dies away.
    hiss = filt(noise(len(t)), [max(85, base * 0.39), min(16573, base * 5.17)], "bandpass")
    hiss = hiss / (rms(hiss) + 1e-6)
    k = (
        (k * 0.69 + hiss * (0.279 + 0.28 * np.exp(-t * 19)) + 0.33 * np.sin(ph * 0.502))
        * m
        * (0.78 + 0.22 * np.sin(ph * 0.092))
    )
    if reverse:
        k = k[::-1]
    r.add("current", at, k, a, pan)


def spring(at, d, f, amp, pan=0):
    # Rubbing a comb with a flexible pick. Pulse spacing follows slide velocity.
    u = time(d)
    k = u / d
    stroke = 0.47 - 0.47 * np.cos(pi * 2 * k)
    ph = phase((16 + stroke * 147) * f / 209)
    pick = np.exp(-8.83 * (1 - np.cos(ph)))
    tonal = zeros(len(u))
    for j, m in enumerate((0.49, 1.36, 2.12, 2.7, 6.13, 8.57)):
        z = signal.iirpeak(f * m, 24 + j * 6, fs=SR)
        v = signal.lfilter(*z, pick + 0.14 * noise(len(u)))
        tonal += normalize(v) * (0.82**j)
    r.add("objects", at, tonal * env(u, 0.056, d * 0.24) * (0.37 + 0.63 * stroke), amp, pan)


def contact():
    for i, on in enumerate((23, 26, 28, 30, 32, 35, 41, 45, 48, 50, 52, 56, 60)):
        t = on / 24
        latch(
            t,
            1227 + rand.uniform(-320, 810),
            0.051 + rand.random() * 0.074,
            0.022 + rand.random() * 0.024,
            -0.23 + 0.034 * i,
            0.54,
        )
        if i in (0, 3, 7, 12):
            latch(t + 0.021, 531, 0.077, 0.031, 0.035 * i - 0.26, 0.29)
    for at in (0.18, 0.776, 2.72, 3.042):
        latch(at, 5484, 0.057, 0.017, 0.1)
        brush(at, 0.039, 1450, 2, 0.016, 0.03)
    shaft(0.01, 4.61, 27.41, 45.9, 0.011, 0.03, 5, 1.48, 0.15)
    brush(3.252, 1.244, 185, 1.87, 0.023, -0.032, True, -2.56)
    metal(4.49, 1068, 0.114, -0.051, 1.11)
    shaft(4.48, 6.943, 32, 41.38, 0.021, -0.42, 11, 0.64, 0.77)
    shaft(4.47, 7.55, 41.4, 30.1, 0.023, 0.53, 9, 1.04, 0.81)
    grit(4.46, 10.63, 0.0063, 1211, 7700, 0.17, 1.33, 1.08)
    for i in range(7):
        v = 4.836 + 0.463 * i
        latch(v, rand.uniform(552, 4560), 0.031, 0.047, -0.37 + 0.107 * i)
    brush(7.142, 1.695, 261.63, 2.7, 0.013, 0.43, True)
    for i in range(13):
        at = 8.41 + 0.136 * i
        pan = 0.55 - 0.083 * i
        u = time(0.565)
        brush(
            at,
            0.565,
            (277.18, 369.99, 415.3, 554.36)[i % 4],
            0.513,
            0.015 + 0.006 * (i % 2),
            pan - 0.14 * u,
        )
        latch(at, 2161 + 0.12 * i, 0.065, 0.040, pan)
    # The room takes the hum of one fan into a massed chord of rotating blades.
    for i, f in enumerate((23.12, 27.5, 34.65, 46.3)):
        shaft(10.79 + 0.036 * i, 4.616, f, f - 0.66, 0.018, (i - 1.5) * 0.451, (8, 6, 5, 4)[i], 0.23, 0.35)
    metal(11, 194, 0.235, 0.02, 0.64)
    for z in range(19):
        at = 11.438 + 0.082 * z
        latch(at, 740 + z * 105, 0.060, 0.084, -0.71 + z * 0.075, 0.86)
        latch(at + 0.021, 930 + z * 116, 0.043, 0.068, 0.67 - z * 0.072, 0.65)
    spring(13.42, 1.45, 106, 0.064, -0.47)
    spring(13.62, 1.53, 264, 0.054, 0.45)
    metal(14.526, 498, 0.297, 0.19, 0.66)
    metal(14.663, 270, 0.193, -0.54, 0.86)
    # Little fragments of the server room separate into the corners of the stereo field.
    for j in range(67):
        u = rand.random() ** 0.74
        latch(
            14.532 + u * 1.42,
            rand.uniform(610, 5120),
            0.092 * (1 - u * 0.8),
            0.137,
            (-1) ** j * (0.18 + 0.78 * u),
            0.68,
        )
    grit(14.58, 1.2, 0.018, 55, 280, 0, 0.48, 0.52)
    for q in (-0.83, 0.78):
        grit(14.79, 3.61, 0.0052, 2930, 11300, q, 0.52, 2.57, lambda t: 1 + 0.69 * smooth_ctrl(t, 0.19))


def sunlight():
    # Upper partials gather at the limb before the first direct light.
    for j in range(67):
        u = rand.random()
        at = 18.69 + 4.23 * (u**0.52)
        n = [69, 73, 76, 80, 81, 85, 88, 92][j % 8]
        porcelain(
            r,
            "current",
            at,
            n,
            rand.uniform(0.33, 1.63),
            0.005 * (0.38 + u),
            rand.uniform(-0.89, 0.89),
            0.71,
            rand.uniform(-8, 8),
        )
    brush(22.027, 1.022, 554.365, 2, 0.027, 0.37, True)
    brush(22.91, 1.155, 1108.7, 3, 0.028, 0.26)
    latch(22.964, 3988, 0.079, 0.184, 0.146, 0.81)
    # The grain of the solar surface is a bank of driven resonant filters.
    for i in range(6):
        t = time(6.5)
        u = t / 6.5
        f = [46.25, 92.50, 138.58, 233, 369, 739][i]
        x = filt(noise(len(t)), [f * 0.648, f * 1.441], "bandpass")
        x = x / (rms(x) + 1e-7)
        gain = 0.22 + 0.24 * np.sin(2 * pi * u + 0.76) ** 2 + 0.32 * abs(smooth_ctrl(t, 0.184 + i * 0.031))
        y = np.tanh(x * (1.3 + 0.48 * np.sin(pi * u * 3)))
        r.add(
            "air", 24.38, y * gain * env(t, 0.56, 1.09), 0.057 - 0.0057 * i, (-1) ** i * (0.11 + i * 0.129)
        )
    for i in range(108):
        d = rand.uniform(0.122, 0.76)
        q = rand.random()
        x = 0.32 - 0.65 * q
        y = time(d)
        v = 50 + q * 1400
        ph = phase(v * (1 + 0.77 * np.sin(y / d * pi) + 0.061 * np.cos(y * 36)))
        mod = np.sin(ph + 2.7 * np.sin(ph * 0.307) + 0.92 * np.sin(ph * 2.19))
        w = mod * env(y, d * 0.24, d * 0.52)
        r.add(
            "current",
            25.03 + rand.uniform(0, 5.19),
            w,
            0.0062 + rand.uniform(0, 0.006),
            x + 0.41 * np.cos(y / d * pi),
        )
    for j in range(11):
        time0 = 31.01 + 0.062 * j
        latch(time0, 1777 - 74 * j, 0.136, 0.078, -0.71 + 0.157 * j, 0.89)
        brush(time0, 0.29, 226 + 31 * j, 3, 0.023, -0.72 + 0.141 * j)
    metal(31.946, 326, 0.165, 0, 0.63)


def solar():
    for side in (-1, 1):
        spring(32.45 + 0.191 * side, 3.644, 179 + side * 58, 0.046, 0.65 * side)
    shaft(32.48, 3.7, 30, 13, 0.019, 0.28, 12, 0.73, 0.48)
    shaft(34.99, 2.62, 23.123, 36.61, 0.022, -0.43, 9, 0.51, 0.23)
    for j in range(10):
        q = j / 9
        t = 32.677 + (np.arccos(1 - 2 * q) / pi) * 3.228
        a = 0.078 + (0.64 - abs(q - 0.5)) * 0.056
        metal(t, 381 + 527 * q, a, 0.62 - q * 1.24, 0.75)
        latch(t + 0.066, 1971 - 741 * q, a * 0.37, 0.040, 0.67 - q * 1.312)
    metal(36.156, 405, 0.24, -0.14, 0.65)
    for i in range(97):
        q = i / 96
        u = rand.random()
        t = 36.41 + 1.276 * q
        latch(t, 1100 + u * 5440, 0.057, 0.037, -0.72 + q * 1.46, 0.73)
        if i % 4 == 0:
            brush(t, 0.425, pitch((66, 73, 78, 80, 85, 85)[(i // 4) % 6]), 3.04, 0.005, -0.71 + q * 1.53)
    metal(37.735, 823, 0.21, -0.24, 0.55)
    for i in range(3):
        brush(37.74 + i * 0.28, 1.554, pitch([56, 63, 68][i]), 2, 0.029, 0.74 - i * 0.7, tilt=-3)
    spring(38.71, 2.47, 349, 0.047, -0.34)
    for j in range(43):
        u = (j / 42) ** 0.55
        latch(38.83 + u * 2.68, 531 + 4510 * u, 0.067, 0.101, 0.62 * np.cos(3 * u), 0.83)
    latch(41.38, 1744, 0.103, 0.057, -0.51)
    brush(42.351, 1.785, 415.3, 2.35, 0.023, -0.38)
    latch(43.73, 3112, 0.085, 0.133, 0.33)
    for j in range(0, 131):
        t = 44.026 + j * 0.0625
        theta = pi - 1.15286 + (t - 46.68) * (2 * 1.15286 / 4.68)
        main = j % 8 == 0
        latch(
            t,
            ((2400 if main else 6718) * (0.41 if t > 46.68 else 1)),
            0.071 if main else 0.022,
            0.036 if main else 0.011,
            0.39 + 0.45 * np.cos(theta),
            0.23,
        )
    for i, t in enumerate([44.27, 46.684, 48.73, 51.36]):
        latch(t, 3112, 0.092, 0.021, -0.41)
        brush(t, 0.244, [1479, 554, 659, 987][i], 3, 0.018, 0.21)
    shaft(46.74, 4.69, 13.76, 15.43, 0.016, -0.46, 7, 0.297, 0.39)
    brush(51.376, 0.612, 207.65, 4, 0.031, 0.11, True)


def rotor():
    # Voltage, from individual switching events to a pitched band of noise.
    for j in range(16):
        t = 52.657 + 0.166 * j
        f = pitch([54, 66, 61, 73, 68, 57][j % 6])
        latch(t, 9.63 * f, 0.062, 0.023, -0.63 + 0.079 * j, 0.427)
        brush(t, 0.431, f, 3.01, 0.012, -0.78 + 0.086 * j)
    for j in range(184):
        u = rand.random()
        t = 55.337 + 3.533 * rand.random() ** 1.63
        pan = 0.8 * np.sin(u * 20)
        d = 0.022 + 0.141 * rand.random() ** 2
        lat = pitch([81, 85, 88, 92, 93, 97][j % 6])
        u = time(d)
        phase0 = phase(lat * (1 + rand.uniform(0.005, 0.512) * np.exp(-u * 188)))
        x = (np.sin(phase0) + 0.289 * np.sin(phase0 * 2.115)) * env(u, 0.001, 0.023) * np.exp(-u * 18)
        r.add("current", t, x, 0.013, pan)
    for j in range(3):
        t = time(5.17)
        hf = pitch([42, 47, 54][j])
        mod = filt(noise(len(t)), [hf * 0.71, hf * 2.11], "bandpass")
        w = np.sin(tau * hf * t + 0.057 * smooth_ctrl(t, 0.017)) * np.tanh(mod * 24)
        r.add("air", 53.714, w * env(t, 1.72, 0.76), 0.043, -0.63 + j * 0.65)
    for j in range(13):
        t = 58.053 + (1.83 * j / 12) ** 1.066
        pan = 0.7 * np.sin(tau * j / 13)
        brush(t, 0.481, 115 + 73 * j, 3.41, 0.019, pan, True, j % 4 - 1.5)
        latch(t + 0.251, 632 + 445 * j, 0.083, 0.078, pan, 0.75)
    metal(60, 324, 0.171, 0.036, 0.79)
    # The optical velocity of a stroboscopic rotor cannot be its real rpm.
    # Modulate the eddies from the exact visible phase, motor partials above it.
    t = time(5.5)
    dt = t - 0.19
    phase0 = 0.217 + 0.37 * t + 3.72 * np.where(dt < 0, 0, np.where(dt < 4.02, dt * dt / 8.04, dt - 2.01))
    speed = np.minimum(np.maximum(dt / 4.02, 0), 1.0)
    for side in (-1, 1):
        blade = 13 * phase0 + side * 0.46
        eddy = 0.66 + 0.23 * np.sin(blade) + 0.18 * np.sin(blade * 2.0 + 0.43)
        base = phase(28.7 + speed * 39.72 + smooth_ctrl(t, 0.253) * 0.063)
        drive = np.sin(base) + 0.37 * np.sin(base * 2)
        drive += 0.15 * np.sin(base * 5 + 0.581 * np.sin(base))
        drive += 0.18 * np.sin(base * 13 + side * 1.071 + 0.802 * np.sin(base)) + 0.081 * np.cos(26 * base)
        air = zeros(len(t))
        for l, h, amt in [(53, 207, 0.36), (207, 1082, 0.19), (1282, 3902, 0.059), (3902, 11228, 0.019)]:
            x = filt(noise(len(t)), [l, h], "bandpass")
            air += amt * x / rms(x)
        w = drive * 0.46 + air * eddy * 1.37
        w *= env(t, 0.517, 0.117) * (0.37 + 0.76 * speed)
        r.add("air", 60, w, 0.11, 0.59 * side + 0.13 * np.sin(phase0))
    grit(63.24, 2.343, 0.012, 1212, 11081, 0.09, 0.79, 0.12)


def charged_drop(at, pan, hz, a, d=0.196, stretch=0.31):
    u = time(d)
    f = hz * (1 + stretch * (1 - np.exp(-31 * u)))
    ph = phase(f)
    x = np.sin(ph) + 0.237 * np.cos(ph * 1.866 + 0.13)
    x *= env(u, 0.0027, d * 0.52) * np.exp(-6.17 * u / d)
    r.add("field", at, x, a, pan)


def exchange():
    # Liquid column with two turbulent bands and a population of tiny bubbles.
    shaft(69.76, 4.96, 19.76, 31.11, 0.021, -0.41, 5, 0.627, 0.48)
    brush(69.473, 0.606, 246.94, 3.34, 0.019, -0.25, True)
    latch(70.006, 2721, 0.11, 0.138, -0.19)
    for j in range(5):
        n = (54, 57, 61, 64, 69)[j]
        t = time(6.7)
        p = np.sin(0.929 * t + 0.11 + j * 1.26)
        x = filt(noise(len(t)), [pitch(n) * 0.85, pitch(n) * 1.272], "bandpass")
        x /= rms(x)
        y = x * (0.49 + 0.43 * np.cos(2.1 * t + 2 * j)) * env(t, 1.011, 1.94)
        r.add("field", 69.88, y, 0.014, 0.68 * p)
    for j in range(276):
        u = rand.random()
        t = 69.916 + 6.734 * u
        theta = -1.72 + 4.121 * u
        if u > 0.63:
            theta += 18 * (u - 0.63)
        pan = np.sin(theta) * 0.724 + rand.uniform(-0.163, 0.163)
        n = [50, 57, 62, 66, 69, 73, 76, 81][j % 8]
        a = 0.0157 * rand.uniform(0.316, 1.974)
        charged_drop(
            t,
            pan,
            pitch(n) * rand.uniform(0.971, 1.017),
            a,
            rand.uniform(0.031, 0.217),
            rand.uniform(-0.11, 0.61),
        )
    for j in range(4):
        f = pitch([47, 54, 62, 73][j])
        t = time(2.02)
        phi = phase(f * (1 + 0.036 * np.cos(4.67 * t) + 0.007 * smooth_ctrl(t, 0.141)))
        y = np.sin(phi + 0.67 * np.sin(phi * 1.508)) * 0.72 + 0.28 * np.sin(phi * 2)
        r.add(
            "current",
            74.338,
            tanhsoft(y) * env(t, 1.204, 0.691),
            0.035 * np.exp(-0.23 * j),
            np.sin(t * 5.172 + j * 0.697) * 0.68,
        )
    for j in range(27):
        t = 76.231 + 1.148 * (j / 26) ** 0.65
        p = 0.69 - 0.053 * j
        latch(t, 711 + 51.6 * j, 0.062, 0.073, p, 0.673)
    spring(76.75, 2.44, 338, 0.034, -0.52)
    metal(77.763, 599, 0.126, 0.12, 0.49)
    for j in range(6):
        t = 78.094 + j * 0.136
        latch(t, 297 + 68 * j, 0.096, 0.106, 0.641 - 0.165 * j, 0.621)
    metal(79.293, 327, 0.165, 0.19, 0.557)
    latch(79.647, 4471, 0.067, 0.064, -0.37)
    latch(79.787, 5547, 0.052, 0.043, -0.231)
    for j in range(39):
        t = 78.211 + j * 0.111
        f = pitch([56, 63, 66, 71][j % 4])
        brush(t, 0.238, f, 2.09, 0.008, 0.45 * np.cos(0.479 * j))
    # The photon release is a refracted copy of a single partial.
    for j in range(196):
        v = rand.random()
        t = 82.105 + v * 6.84
        f = pitch([62, 66, 69, 73, 78, 81, 85, 88, 92, 93, 97, 100][j % 12])
        d = 0.119 + 1.819 * rand.random()
        u = time(d)
        bend = rand.uniform(-1.33, 1.37)
        p = phase(f * (1 + 0.011 * bend * np.cos(u * pi / d) + 0.0017 * smooth_ctrl(u, 0.125)))
        x = np.sin(p + np.sin(p * 2.34) * 0.09) + 0.24 * np.sin(p * 0.5021)
        x *= env(u, d * rand.uniform(0.19, 0.67), d * 0.58)
        gain = 0.0061 * (0.47 + 1.16 * np.exp(-(((v - 0.254) * 5.4) ** 2)))
        r.add("current", t, x, gain, 0.873 * np.sin(1.912 * (v * 6.84 + u) + j * 0.547))
    latch(83.813, 6626, 0.122, 0.227, -0.357, 0.777)
    t = time(1.21)
    z = 1 / (1 + ((t - 0.577) * 6.43) ** 2)
    for j in (0, 1, 2):
        x = filt(noise(len(t)), [400 * 2**j, 537 * 2**j], "bandpass")
        x /= rms(x)
        r.add("air", 83.372, x * env(t, 0.194, 0.281) * z, 0.015, 1.54 * (t / 1.21 - 0.5))
    brush(87.585, 1.521, 246.94, 2.49, 0.033, -0.19, True)


def tanhsoft(x):
    return np.tanh(x * 1.27) * 0.82


def shell():
    # Shield and redundant processors. Three slightly different double-stops.
    metal(89.228, 257, 0.134, 0.04, 0.747)
    for i in range(8):
        t = 90.485 + i * 0.057
        latch(t, 331 + i * 65, 0.113, 0.217, -0.71 + 0.203 * i, 0.65)
    for j in range(4):
        spring(90.594 + 0.367 * j, 2.759 - 0.271 * j, 154 + 37 * j, 0.036, -0.71 + 0.465 * j)
    shaft(90.688, 2.345, 17.41, 32.7, 0.031, 0.08, 5, 0.27, 0.676)
    shaft(92.648, 2.651, 25, 14, 0.022, -0.52, 11, 0.782, 0.19)
    metal(92.718, 494, 0.101, 0.421, 0.49)
    latch(93.226, 1712, 0.067, 0.175, -0.348)
    for j in range(15):
        u = (j / 14) ** 0.63
        t = 93.582 + 1.23 * u
        latch(t, 633 + 202 * j, 0.089, 0.073, 0.71 * (-1) ** j * (1 - u), 0.774)
    metal(94.771, 244, 0.194, -0.315, 0.823)
    metal(95.137, 436, 0.167, 0.214, 0.712)
    metal(95.392, 316, 0.21, 0.172, 0.93)
    latch(95.497, 2661, 0.072, 0.054, -0.441)
    for j in range(3):
        t = 96.699 + 0.177 * j
        p = -0.351 + 0.351 * j
        spring(t - 0.902, 0.901, 211 + 41 * j, 0.053, p)
        shaft(t - 0.855, 0.909, 28.61, 20.6, 0.021, p, 7 + j, 0.077, 0.161)
        latch(t - 0.049, 724 + 116 * j, 0.126, 0.069, -p)
        grit(t - 0.143, 0.232, 0.021, 80, 1062, p, 0.136, 0.079, bus="objects")
        latch(t + 0.008, 171 + 43 * j, 0.217, 0.195, p, 0.51)
        metal(t, 792 + 94 * j, 0.231, p, 0.784)
        latch(t + 0.081, 3136 + j * 771, 0.117, 0.041, p)
    # Charge track. A tiny series of impacts at half speed then one full-band spike.
    brush(97.442, 1.211, 123.47, 3.057, 0.051, 0.13, True)
    brush(98.479, 0.487, 739.98, 2.047, 0.035, -0.139)
    for j in range(78):
        t = 98.591 + 1.076 * (j / 77) ** 1.65
        latch(t, 1121 + rand.random() * 5917, 0.050, 0.024, 0.683 * np.cos(j * 0.13), 0.45)
    u = time(3.578)
    f = phase(1318.51 * (1 + 0.047 * np.cos(u * 1.31)))
    x = np.sin(f + 0.48 * np.sin(f * 0.4131)) + 0.31 * np.sin(f * 2)
    x *= env(u, 0.39, 0.173) * (0.18 + 0.76 * (u / 3.578) ** 1.74) * (0.71 + 0.26 * np.cos(48 * u))
    r.add("current", 98.813, x, 0.0234, -0.647 + 0.722 * u / 3.578)
    for j in range(21):
        t = 100.407 + 1.754 * (j / 20) ** 0.731
        latch(t, 5811 - 122 * j, 0.033, 0.007, -0.431 + 0.0178 * j, 0.341)
    t = time(0.281)
    x = noise(len(t)) * np.exp(-47 * t) * env(t, 0.001, 0.08)
    x += filt(noise(len(t)), [307, 1321], "bandpass") * np.exp(-23 * t) * 2.144 * env(t, 0.0009, 0.07)
    r.add("objects", 102.1875, normalize(x), 0.281, -0.06)
    latch(102.191, 2138, 0.241, 0.231, 0.117, 0.811)
    grit(102.18, 0.453, 0.017, 184, 2356, -0.192, 0.017, 0.409)
    for n, f in enumerate((312, 1192, 6843, 9413)):
        latch(102.207 + 0.007 * n, f, 0.101, 0.157 + n * 0.014, 0.236 * (-1) ** n, 0.491)
    brush(102.217, 0.157, 329.62, 3.201, 0.031, 0.516)
    for j in range(59):
        u = rand.random() ** 2
        t = 102.211 + u * 0.391
        latch(t, 571 + 6148 * rand.random(), 0.058 * (1 - u), 0.031, rand.uniform(-0.81, 0.81), 0.684)
    latch(102.862, 4491, 0.115, 0.067, -0.491, 0.413)
    latch(103.138, 4819, 0.111, 0.072, 0.48, 0.431)
    grit(103.074, 0.329, 0.009, 2409, 7836, -0.41, 0.279, 0.026)
    latch(103.391, 2922, 0.143, 0.154, 0.09, 0.661)
    for j in range(14):
        u = (j / 13) ** 0.41
        latch(103.509 + 0.456 * u, 2479 + 292 * j, 0.052, 0.021, 0.639 * np.cos(j * 2.4), 0.41)
    grit(103.58, 0.72, 0.023, 83, 414, 0, 0.415, 0.293)


def short_grain(at, length, hz, gain, pan, bus="current", drift=0.13, edge=0.08):
    # Inharmonic sidebands make the foreground grains quite distinct from
    # the tuned keys behind them. All delays stay on the audio sample grid.
    t = time(length)
    z = t / length
    f = hz * (1 + drift * (z - 0.5))
    w = phase(f)
    k = np.sin(w + edge * np.sin(w * 1.476)) + 0.15 * np.sin(1.681 * w)
    k += noise(len(k)) * 0.165
    r.add(bus, at, k * env(t, 0.33 * length, 0.67 * length), gain, pan)


def optic():
    # Thirteen leaves. Model the teeth scraping a guide and the double stop.
    shaft(104.039, 1.268, 18.49, 22.38, 0.031, 0.05, 13, 0.283, 0.262)
    for j in range(13):
        q = j / 12
        at = 104.231 + 0.936 * (0.812 * q + 0.188 * (0.5 - 0.5 * np.cos(pi * q)))
        p = 0.39 * np.cos(tau * q)
        latch(at, 911 + 1348 * q, 0.044, 0.043, p, 0.456)
        latch(at + 0.0178, 2381 - 306 * q, 0.026, 0.017, -p, 0.60)
        short_grain(at + 0.002, 0.08, 611 + 19 * j, 0.009, p, "objects", -0.116, 0.342)
    spring(104.086, 1.153, 148, 0.031, -0.211)
    grit(104.336, 0.942, 0.014, 330, 3783, 0.01, 0.331, 0.242, bus="objects")
    metal(105.227, 297, 0.112, -0.07, 0.736)
    latch(105.263, 861, 0.087, 0.097, 0.115, 0.63)
    # A contact on the truss, slowed until only its modes remain.
    for i, n in enumerate((35, 42, 54, 57, 61)):
        u = time(3.921)
        pl = 0.441 * np.cos(i * 1.764)
        p = phase(pitch(n) * (1 + 0.0021 * smooth_ctrl(u, 0.581)))
        y = np.sin(p + 0.18 * np.sin(2.13 * p)) + 0.41 * np.sin(p * 2.0021) + 0.23 * np.sin(p * 5.006)
        y *= env(u, 0.69, 2.792) * (0.769 + 0.197 * np.cos(tau * 0.813 * u + i))
        r.add("current", 104.342 + i * 0.042, y, 0.0131 / (i + 1) ** 0.426, pl)
    # Two caustics travel across the foil. The second opens into harmonics
    # of a D major ninth just after the question.
    for t0, d, a, pan in [(106.5625, 0.534, 0.62, 0.387), (111.04167, 1.779, 1.0, 0.535)]:
        angle = rand.uniform(0.7, 2.2)
        for j, n in enumerate([73, 76, 81, 85, 88, 92]):
            f = pitch(n)
            pan0 = pan + 0.051 * j
            u = time(d * rand.uniform(0.83, 1.121))
            ph = phase(f * (1 + (0.0108 - 0.019 * u / d) * smooth_ctrl(u, 0.37)))
            y = np.sin(ph + 0.112 * np.cos(4.982 * ph)) + 0.221 * np.sin(2.001 * ph)
            y *= env(u, d * 0.34, d * 0.63) * (0.83 + 0.17 * np.cos(16 * u + angle * j))
            r.add(
                "current", t0 - d * 0.33 + 0.021 * (j - 2), y, 0.011 * a * (0.84**j), pan0 - u * 0.341 / d
            )
        for j in range(56):
            span = rand.uniform(-1, 1)
            short_grain(
                t0 + span * d * 0.346,
                rand.uniform(0.011, 0.093),
                rand.uniform(1870, 6631),
                a * (1 - 0.812 * abs(span)) * 0.006,
                pan - 0.33 * span,
                "air",
            )
    # Aperture closes down as the measurement trace is drawn in both directions.
    for i in range(32):
        q = i / 32
        t0 = 114.61 + 0.826 * q**0.652
        for j in (-1, 1):
            short_grain(
                t0,
                0.062,
                rand.uniform(330, 5911) * (1 - 0.57 * q),
                0.009 * (1 - q**0.5 * 0.4),
                j * 0.83 * q,
                "current",
                -0.27,
            )
    brush(114.443, 0.872, 220, 2.45, 0.022, -0.143, False, -1)
    grit(114.519, 1.102, 0.014, 58, 457, 0.01, 0.45, 0.612)
    # Sender and receiver have different cavities. Travel across stereo is
    # stretched to the optical diagram, as is the light pulse in the picture.
    for at, p, hz, gain in [
        (115.336, 0.24, 3451, 0.067),
        (116.53, -0.26, 2547, 0.071),
        (116.948, -0.33, 1109, 0.095),
        (118.111, 0.23, 1479, 0.107),
    ]:
        latch(at, hz, gain, 0.106, p, 0.479)
        charged_drop(at + 0.027, p, hz / 2, 0.036, 0.289, 0.033)
        latch(at + 0.082, hz * 1.79, gain * 0.571, 0.081, p * 0.83, 0.361)
    for j in range(49):
        f = j / 48
        q = f**0.857
        short_grain(
            116.941 + 1.135 * q,
            0.069,
            554.365 * (1, 2, 2.668, 3, 3.364, 4)[rand.integers(6)],
            0.010,
            -0.421 + 0.803 * f,
            "current",
            0.02,
            0.401,
        )
    brush(118.103, 0.58, 369.994, 1.97, 0.026, 0.24)
    shaft(118.728, 2.224, 41.59, 17.52, 0.026, -0.372, 5, 0.18, 0.562)
    spring(119.157, 1.487, 187, 0.029, -0.242)
    latch(118.992, 370, 0.16, 0.147, -0.237, 0.77)
    latch(119.042, 979, 0.071, 0.211, -0.192, 0.64)
    grit(119.126, 1.443, 0.0034, 673, 5411, -0.032, 0.74, 0.39)
    # The departure of a tightly focused pulse. One small electric discharge,
    # then a magnetic field spiralling around the carrier.
    u = time(0.991)
    ph = phase(987.767 * (1 + 0.023 * np.cos(tau * u * 3.61)))
    k = np.sin(ph + 0.57 * np.sin(3 * ph + 0.369 * np.sin(ph))) + 0.086 * np.sin(ph * 6)
    k *= env(u, 0.72, 0.149) * np.clip(0.48 + 0.4 * np.sin(ph * 0.051), 0, 1)
    r.add("current", 120.13, k, 0.03, -0.247)
    latch(120.939, 3557, 0.149, 0.176, -0.237, 0.791)
    grit(120.931, 0.309, 0.031, 117, 2274, 0.14, 0.006, 0.241)
    t = time(1.273)
    x = phase(246.942 * (1 + 0.167 * np.exp(-t * 44)))
    v = np.sin(x + 0.316 * np.sin(5.005 * x)) + 0.22 * np.sin(x * 2.992)
    v *= env(t, 0.005, 1.181) * (0.83 + 0.14 * np.sin(x * 0.24))
    r.add("current", 120.944, v, 0.053, -0.41 + 1.13 * np.minimum(1, t / 0.661))
    for j in range(192):
        q = rand.random()
        at = 121.024 + 1.391 * q * q
        short_grain(
            at,
            rand.uniform(0.014, 0.141),
            rand.uniform(1431, 8407),
            (0.021 - 0.013 * q),
            -0.452 + 0.882 * q,
            "current",
            rand.uniform(-0.086, 0.056),
            0.197,
        )


def cartography():
    # Read nine parallel traverses from the actual elevation grid and use
    # the resulting envelopes twice, once as tone and again as turbulent air.
    data = np.memmap("build/valley.bin", dtype="<f4", mode="r", shape=(4, 1153, 1153, 4))
    t = time(5.26)
    pos = t / t[-1]
    for j, n in enumerate([45, 52, 61, 66, 68, 73, 76, 80, 85]):
        y = np.array(data[0, 432 + 31 * j, 309:844, 0], dtype=float)
        k = np.clip((y + 20) / np.percentile(y, 99), 0, 1)
        m = np.interp(pos, np.linspace(0, 1, len(y)), k).astype("f")
        e = env(t, 1.711, 1.58)
        f = pitch(n)
        p = phase(f * (1 + 0.0216 * (m - 0.414)))
        z = np.sin(p + 0.27 * np.sin(p * 3.026)) + 0.247 * np.sin(p * 1.993)
        z *= e * (0.19 + 0.81 * m)
        pan = 0.173 * (j - 4) + 0.062 * np.cos(2.3 * t)
        at = 121.898 + 0.063 * j
        r.add("current", at, z, 0.0161, pan)
        x = filt(noise(len(t)), [f * 0.71, f * 2.441], "bandpass", 2)
        x *= e * (0.299 + 0.701 * m) / (rms(x) + 1e-6)
        r.add("air", at + 2.291, x, 0.00462, pan)
        for q in np.nonzero(np.diff(k) > 0.072)[0][::2]:
            short_grain(
                124.067 + 2.098 * q / len(k) + 0.001 * j,
                0.052,
                f * (2 + 0.008 * q),
                0.011,
                pan[q],
                "current",
                0.05,
                0.12,
            )
    # Tape-like particles draw the lines of the map. The left side comes in last.
    for j in range(183):
        q = rand.random()
        t = 124.23 + 1.612 * q
        p = 1.71 * q - 0.821
        latch(t, rand.uniform(1830, 7000), 0.017 + rand.random() * 0.011, 0.012, p, 0.427)
    latch(125.358, 1272, 0.142, 0.093, 0.052, 0.657)
    brush(125.209, 0.766, 184.997, 3.19, 0.022, -0.197)
    charged_drop(126.783, -0.503, 659.255, 0.032, 0.223, 0.006)
    latch(126.814, 2493, 0.049, 0.034, -0.396, 0.487)


def breeze(at, d, bands, gain, att, rel, pan=0.59):
    # Three scales of pressure change and the much faster tremor at the
    # tips of the needles. Both channels share the same large gusts.
    t = time(d)
    weather = np.clip(0.78 + smooth_ctrl(t, 1.125) * 0.241, 0.26, 1.26)
    k = env(t, att, rel)
    for side in (-1, 1):
        x = zeros(len(t))
        for i, (a, b, w) in enumerate(bands):
            wind = filt(noise(len(t)), [a, b], "bandpass", 3)
            gain1 = np.clip(
                1 + 0.262 * smooth_ctrl(t, 0.65 / (i + 1)) + 0.106 * smooth_ctrl(t, 0.023), 0.137, 1.627
            )
            x += w * wind * gain1 / rms(wind)
        r.add("air", at, x * k * weather, gain, pan * side + 0.048 * np.sin(3.447 * t + side))


def thrush(at, shape, d, level, pan, trill=0.0):
    # Coupled whistles, with two short reflections coming back off the ridge.
    t = time(d)
    u = t / d
    f = np.interp(u, np.linspace(0, 1, len(shape)), shape).astype("f")
    f = ndimage.gaussian_filter1d(f, 26)
    f *= 1 + np.sin(tau * (t * 26 + 3.2 * t * t)) * (0.0039 + trill * u) + 0.005 * smooth_ctrl(t, 0.025)
    ph = phase(f)
    v = phase(f * (1.996 + 0.0032 * np.sin(49 * t)))
    x = np.sin(ph + 0.069 * np.sin(v)) + 0.066 * np.sin(v) + 0.028 * np.sin(3 * ph)
    x += 0.028 * filt(noise(len(t)), [2209, 5271], "bandpass")
    x *= env(t, 0.017, 0.042) * (0.71 + 0.26 * np.sin(4 * u + 0.518)) * (0.89 + 0.106 * np.sin(t * 69))
    r.add("field", at, x, level, pan)
    r.add("field", at + 0.049, filt(x, 3600), level * 0.24, pan * 0.413)
    r.add("field", at + 0.18, filt(x, 3300), level * 0.13, -pan * 0.841)
    r.add("field", at + 0.301, filt(x, 2391), level * 0.105, -pan)


def tinder(at, d, level, pan):
    # One release of trapped gas, with a woody mode and a brittle top.
    u = time(d)
    f = rand.uniform(390, 1573)
    ph = phase(f * (1 + 0.096 * np.exp(-200 * u)))
    x = filt(noise(len(u)), [1637, 15270], "bandpass") * np.exp(-177 * u)
    x += 0.431 * filt(noise(len(u)), [178, 2806], "bandpass") * np.exp(-34 * u)
    x += np.sin(ph) * np.exp(-259 * u) * rand.uniform(0.13, 0.68)
    x += 0.141 * np.sin(0.51 * ph) * np.exp(-105 * u)
    x *= env(u, 0.0004, 0.011)
    r.add("field", at, normalize(x), level, pan)


def wood():
    breeze(
        126.041,
        9.064,
        [(47, 161, 0.43), (250, 448, 0.51), (482, 1741, 0.331), (1487, 4811, 0.226)],
        0.0191,
        3.29,
        1.38,
    )
    breeze(
        128.674, 3.715, [(527, 991, 0.23), (621, 2813, 0.69), (2122, 7730, 0.62)], 0.007, 1.34, 1.891, 0.416
    )
    breeze(
        131.37,
        3.694,
        [(818, 1397, 0.264), (2701, 7731, 0.426), (7333, 9771, 0.472)],
        0.007,
        0.827,
        0.994,
        0.77,
    )
    # Answers on opposite sides of the valley, in the spaces between lines.
    thrush(129.491, [1720, 2210, 2455, 2316, 2291], 0.146, 0.011, -0.583)
    thrush(129.664, [2594, 2610, 2664, 2590, 2437, 2191], 0.239, 0.014, -0.536, 0.012)
    thrush(129.944, [2231, 2180, 1984, 2070, 1584], 0.169, 0.012, -0.462, 0.016)
    thrush(131.759, [2316, 2663, 2497, 2611, 2182], 0.183, 0.005, 0.62)
    thrush(132.143, [1953, 2118, 2373, 2193, 1854, 1745], 0.187, 0.006, 0.67, 0.022)
    thrush(132.715, [1782, 2107, 2214, 2241, 2193, 2122], 0.238, 0.015, -0.39)
    for j in range(4):
        f = rand.uniform(2176, 2393)
        thrush(133.006 + j * 0.079, [f, f * 1.14, f * 1.16, f], 0.072, 0.011 - 0.001 * j, -0.351, 0.014)
    thrush(133.436, [2583, 2601, 2392, 2291, 2136, 1868, 1771], 0.293, 0.016, -0.223, 0.018)
    # Thermal acquisition dissolves the high air along a diagonal.
    for j in range(249):
        u = rand.random()
        hz = rand.uniform(3891, 8944) * (1 - 0.876 * u)
        at = 134.144 + u * 1.274
        short_grain(
            at,
            rand.uniform(0.008, 0.081),
            hz,
            0.009 * (1 - 0.43 * u),
            1.676 * u - 0.851,
            "current",
            -0.06,
            0.68,
        )
        if j % 7 == 0:
            latch(at + 0.031, hz * 0.67, 0.034, 0.018, 1.68 * u - 0.84, 0.53)
    brush(134.277, 1.276, 246.94, 2.47, 0.014, 0.03, True, 0.572)
    for j in range(2):
        at = (135.625, 137.0833)[j]
        latch(at, 4752, 0.094 - j * 0.028, 0.067, 0.03, 0.41)
        latch(at + 0.016, 1744, 0.061 - j * 0.02, 0.076, -0.11, 0.63)
        charged_drop(at, 0.0, 1108.73 if not j else 987.767, 0.053 - j * 0.015, 0.318, 0.014)
        grit(at, 0.164, 0.014, 871, 7523, 0.017, 0.006, 0.12)
    for j in range(4):
        latch(
            135.726 + j * 0.146,
            3072 - 470 * j,
            0.056 - j * 0.007,
            0.057,
            (-1) ** j * (0.21 - 0.033 * j),
            0.53,
        )
    # The ring opens and the first bright partial turns into a cinder.
    for j in range(52):
        u = rand.random()
        p = (-1) ** j * (0.11 + 0.721 * u)
        short_grain(137.967 + u * 0.91, 0.093, rand.uniform(1100, 4920), 0.006, p, "air", 0.04, 0.18)
    breeze(
        138.048,
        7.07,
        [(82, 337, 0.62), (431, 911, 0.32), (992, 3764, 0.43), (4000, 7400, 0.231)],
        0.0131,
        0.89,
        1.618,
    )
    breeze(
        139.683,
        4.57,
        [(411, 1777, 0.844), (1706, 4751, 0.293), (4976, 10912, 0.21)],
        0.0091,
        1.654,
        1.248,
        0.717,
    )
    for i in range(2):
        u = time(6.517)
        e = env(u, 1.614, 1.151) * (0.619 + 0.39 * np.sin(u * 0.61))
        flick = np.clip(0.769 + 0.23 * smooth_ctrl(u, 0.14) + 0.12 * smooth_ctrl(u, 0.018), 0.091, 1.2)
        low = filt(noise(len(u)), [98, 309], "bandpass", 3)
        high = filt(noise(len(u)), [2131, 7340], "bandpass")
        tick = filt(noise(len(u)), [689, 1737], "bandpass", 3)
        y = low / rms(low) + 0.277 * high / rms(high) * flick**2 + 0.517 * tick / rms(tick)
        r.add("field", 138.001 + i * 0.072, y * flick * e, 0.017, -0.21 + i * 0.559)
    for i in range(521):
        u = rand.random()
        at = 138.23 + u * 6.11
        mag = 0.004 + 0.091 * (rand.random() ** 7)
        weight = (0.21 + 0.79 * np.sin(pi * u)) * (1 - u**9)
        tinder(at, rand.uniform(0.015, 0.102), weight * mag, 0.19 * u + rand.uniform(-0.21, 0.39))
    for t0 in [138.593, 139.125, 139.384, 140.366, 140.818, 141.213, 142.365, 143.683]:
        pan = rand.uniform(-0.14, 0.372)
        tinder(t0, 0.137, rand.uniform(0.083, 0.143), pan)
        for i in range(9):
            u = rand.random() ** 1.72
            tinder(t0 + 0.013 + u * 0.149, 0.036, 0.061 * (1 - 0.72 * u), pan + rand.uniform(-0.091, 0.09))


def message():
    # Snaps in the wood narrow in pitch and stereo width as the image becomes an address.
    for j in range(447):
        u = rand.random()
        at = 143.628 + 1.725 * (1 - (1 - u) ** 1.25)
        a = 0.113 + 0.887 * (1 - u)
        f = rand.uniform(916, 8471) * a + pitch(78) * u
        pan = rand.uniform(-0.881, 0.881) * (1 - u)
        short_grain(
            at, rand.uniform(0.009, 0.089), f, 0.0064 + 0.003 * a, pan, "current", -0.12 * a, 0.34 * a
        )
    for j, n in enumerate([54, 57, 61, 64, 69, 73]):
        u = time(1.582)
        q = (u / u[-1]) ** 1.46
        ph = phase(pitch(n) * (1 + 0.128 * (1 - q)))
        y = np.sin(ph + (0.701 - 0.621 * q) * np.sin(2.13 * ph)) + 0.246 * np.sin(ph * 1.501)
        r.add("current", 143.698 + 0.016 * j, y * env(u, 0.63, 0.49), 0.0095, (-1) ** j * (0.81 * (1 - q)))
    grit(143.893, 1.539, 0.017, 87, 914, 0.046, 0.336, 0.326)
    latch(145.366, 1261, 0.121, 0.109, 0, 0.712)
    latch(145.411, 3417, 0.051, 0.061, 0.07, 0.433)
    charged_drop(145.371, 0, 739.99, 0.046, 0.28, 0.015)
    for j in range(12):
        latch(145.392 + j * 0.019, 3128 + j * 123, 0.032 - j * 0.0014, 0.016, -0.21 + 0.036 * j, 0.37)
    # The keystrokes are softer and closer than those in the opening room.
    for i, on in enumerate((23, 26, 28, 30, 32, 35, 41, 45, 48, 50, 52, 56, 60)):
        at = 148.32 + on / 24
        pan = -0.212 + i * 0.036
        latch(
            at, rand.uniform(833, 1922), rand.uniform(0.071, 0.116), rand.uniform(0.024, 0.043), pan, 0.438
        )
        if i in (0, 2, 5, 8, 12):
            latch(at + 0.019, rand.uniform(393, 612), 0.062, 0.047, pan * 0.71, 0.34)
            latch(at + 0.059, rand.uniform(797, 1411), 0.028, 0.034, pan * 0.76, 0.32)
    for at in (148.034, 148.433, 149.046, 151.334):
        latch(at, 2947, 0.043, 0.028, 0, 0.46)
    # In the last chord the bearings of the original fan reappear as a low fifth.
    for i in (0, 1):
        t = time(3.79)
        ph = phase(pitch((30, 37)[i]) * (1 + 0.063 * np.exp(-t * 2.936)))
        x = np.sin(ph) + 0.431 * np.sin(2 * ph) + 0.093 * np.sin(ph * 7 + 0.171 * np.cos(ph))
        r.add("air", 151.58 + 0.027 * i, x * env(t, 0.323, 2.442), 0.028, -0.28 + 0.56 * i)
    impulse(r, "objects", 151.661, 30, 0.153, 0.896, 0.0)


def mixer():
    for bus in ("objects", "current", "air", "field"):
        r.lines[bus] = filt(r.lines[bus], 30, "highpass")
    o, a, w, f = [r.lines[x] for x in ("objects", "current", "air", "field")]
    reverb = room(o * 0.72 + a * 0.42 + w * 0.16 + f * 0.095, 2.32, 0.019, 6730, 415)
    r.lines["fx"] = 1.167 * o + a + w + f + 0.264 * reverb


if __name__ == "__main__":
    contact()
    sunlight()
    solar()
    rotor()
    exchange()
    shell()
    optic()
    cartography()
    wood()
    message()
    mixer()
    r.save()
