"""Broad resonances, foundry abrasion, magnetics and rhythmic counterpoint."""

from math import pi

import numpy as np
from console import SR, TAU, add, ads, band, cos, exp, filt, pitch, rms, rng, sin, smooth, time
from instruments import pressure
from scipy.fft import irfft, next_fast_len


def cavity(at, duration, notes, level, attack, release, grain=0.632, spread=0.763, bend=0, form=0, gate=0):
    """Build a bowed metal ensemble in the frequency domain.

    The body has two banks of partials, each with a finite width, rather
    than perfectly tuned oscillators. A moving excitation moves from
    the lower cavity to a cluster of upper formants.
    """
    t = time(duration)
    length = next_fast_len(len(t) + 16064)
    freq = np.fft.rfftfreq(length, 1 / SR)
    lower = np.zeros_like(freq)
    upper = np.zeros_like(freq)
    for k, n in enumerate(notes):
        f = pitch(n)
        for i in range(1, min(87, round(13200 / f))):
            harmonic = i * f * (1 + 0.0000071 * grain * i * i)
            width = (0.36 + grain * 0.91 + harmonic * 0.0068) * (0.641 + grain * 0.81)
            b0, b1 = np.searchsorted(freq, [harmonic - 4.1 * width, harmonic + 4.1 * width])
            bell = np.exp(-0.5 * ((freq[b0:b1] - harmonic) / width) ** 2) / np.sqrt(width)
            weight = (1 if i % 2 else 0.79) * (1.13 - 0.11 * k)
            weight *= rng.uniform(0.651, 1.349)
            mids = (
                0.384
                + 0.84 * exp(-(((harmonic - 461 - 57 * form) / 178) ** 2))
                + 1.13 * exp(-(((harmonic - 931 + 85 * form) / 371) ** 2))
            )
            breath = (
                0.14
                + 1.17 * exp(-(((harmonic - 1760 - 394 * form) / 737) ** 2))
                + 0.28 * exp(-(((harmonic - 3660) / 2249) ** 2))
            )
            lower[b0:b1] += bell * weight * mids / (i**0.91)
            upper[b0:b1] += bell * weight * breath / (i**0.58)
    high = smooth(0, attack + 0.63, t) * (0.69 + 0.31 * sin(t * 2.114 + 0.39 * form))
    wide = []
    for side in range(2):
        # A coherent, stationary resonator can be played at varying
        # speed. Small common pitch errors keep the two ears coupled.
        phase = TAU * rng.random(len(freq))
        partials = cos(phase) + 1j * sin(phase)
        lo = irfft(lower * partials, n=length)[: len(t)]
        air = irfft(upper * partials, n=length)[: len(t)]
        y = lo / rms(lo) + air / rms(air) * high * grain * 0.59
        read = t + 0.000149 * sin(TAU * t * 0.842 + side * 0.43)
        read += bend * 0.00241 * np.sin(pi * t / duration) ** 2
        signal = np.interp(read, t, y) * (0.95 + 0.05 * sin(t * 0.83 + side * pi))
        wide.append(signal)
    a, b = wide
    x = np.column_stack((a + (0.95 - spread) * b, b + (0.95 - spread) * a))
    env = ads(t, attack, release)
    if gate > 0:
        env *= 1 - gate * (np.maximum(0, sin(4 * pi * t - 0.31)) ** 2)
    add(at, x * env[:, None], level, 0, "harmony", 0.076, 0.15)


def scrape(at, length, drive=0.16, pan=0.0, tone=1, nap=0):
    """Contact patch sliding across metal. Bristles snag and slip."""
    t = time(length)
    x = t / length
    env = smooth(0, 0.247, x) * smooth(1, 0.923, x)
    p = TAU * (t * (146.1 * tone + 743.1 * x)) + 1.21 * sin(4.38 * x) + nap * 0.51
    band1 = band(t, 389 * tone, 1740 * tone)
    band2 = band(t, 2110 * tone, min(16500, 8225 * tone))
    bristle = 0.22 + 0.78 * ((sin(p) + 1) * 0.5) ** 5
    rasp = band1 * (0.871 - 0.42 * x) + band2 * (0.21 + 0.49 * x)
    rasp *= bristle + 0.15 * band(t, 122, 577)
    ring = (sin(p * 2.86) + sin(3.973 * p + 0.43)) * exp(-(((x - 0.761) / 0.054) ** 2))
    raw = np.tanh(1.1 * rasp + 0.118 * ring) * env
    add(at, raw, drive, pan, "air", 0.157, 0.149)


def strike(at, amp, pan=0, tone=1, tail=0.193):
    """Two pieces of metal meeting. Sparse, detuned modes in the
    mounting plate, short broadband crush and a low resonating shell."""
    t = time(tail)
    p = t * tone
    y = np.zeros_like(t)
    for f in rng.uniform(330, 3787, 17):
        y += sin(TAU * f * p + rng.uniform(0, TAU)) * exp(-p * (11 + f * 0.0123)) * (320 / f) ** 0.31
    noise = band(t, 224 * tone, 1606 * tone)
    high = band(t, 3210, 12210)
    s = exp(-t * 178) * (0.732 * noise + 0.57 * high)
    s += 0.154 * y + 0.126 * noise * exp(-t * 31)
    sub = sin(2 * pi * 119 * p + 3.8 * (1 - exp(-t * 301))) * exp(-t * 39) * 0.41
    h = ads(t, 0.000256, 0.026)
    add(at, np.tanh(0.95 * s) * h, amp, pan, "body", 0.297, 0.21)
    add(at, sub * h, amp, 0, "body", 0.187, 0.116)


def induction_bass(at, n, duration, amp, grit=0.45, pan=0):
    """A short unstable current pulse, with a clean fundamental."""
    f = pitch(n)
    t = time(duration)
    a = ads(t, 0.0029, 0.029)
    p = TAU * f * t + 1.53 * (1 - exp(-t * 64.3)) + 0.046 * sin(41 * t)
    carrier = sin(p) + 0.431 * sin(2.001 * p - 0.327) + 0.17 * sin(3 * p + 2.121)
    excitation = 0.26 * band(t, 84, 451) + 0.16 * band(t, 474, 1559)
    s = np.tanh((carrier + excitation * grit) * (0.92 + grit * 3.212))
    s = filt(s, 1150 + grit * 1392)
    s *= a * exp(-t * 2.96 / duration)
    add(at, s, amp, pan, "body", 0.06, 0.034)


def texture():
    cavity(0.273, 5.245, [42, 49, 61], 0.024, 1.84, 1.569, 0.68, 0.6, 1.11)
    cavity(2.461, 3.227, [54, 68, 73, 78], 0.017, 1.851, 0.487, 0.46, 0.85, -0.31, 2)
    scrape(4.949, 0.281, 0.063, -0.17, 1.18)
    scrape(5.301, 0.292, 0.087, 0.24, 0.74)
    # Brittle shearing under pressure, then the broad body of the blast.
    t0 = 172 / 30
    t = time(1.438)
    for side in (-1, 1):
        low = band(t, 56, 397)
        mid = band(t, 324, 1123)
        hi = band(t, 1565, 9731)
        fractures = sum(
            rng.uniform(0.3, 1) * exp(-abs(t - rng.exponential(0.027)) / 0.00082) for _ in range(12)
        )
        tear = 0.676 * hi * fractures + mid * exp(-28 * t) + 0.62 * low * exp(-13 * t)
        s = np.tanh(1.23 * tear) + 0.24 * low * exp(-3.84 * t) * (0.63 + 0.37 * sin(19 * t + side))
        add(t0 + 0.001 * (side + 1), s * ads(t, 0.00019, 0.052), 0.33, 0.71 * side, "body", 0.217, 0.234)
    strike(t0, 0.322, 0.15, 0.808, 0.644)
    pressure(t0 + 0.017, 30, 0.338, 1.237, 0.146)
    induction_bass(t0 + 0.012, 30, 1.024, 0.23, 0.362)
    cavity(5.725, 3.655, [38, 50, 54, 61, 68], 0.056, 0.229, 1.78, 0.896, 0.856, 0.417)
    cavity(8.281, 4.913, [35, 42, 49, 54, 61], 0.047, 1.495, 0.84, 0.693, 0.771, 0.91, 1)
    scrape(10.071, 0.421, 0.071, 0.253, 0.6)
    strike(10.492, 0.154, 0.12, 0.76, 0.197)
    scrape(12.603, 0.182, 0.052, -0.12, 1.36)
    scrape(13.398, 0.193, 0.135, 0.56, 1.07)
    for i in range(26):
        at = 13.58 + 0.031 * i + 0.0009 * (25 - i) ** 2 * 0.61 - 0.341 + 0.46 * smooth(0, 26, i)
        size = 0.037 + 0.026 * sin(i * 0.237) ** 2
        scrape(
            at - size * 0.844,
            size,
            0.171 * (0.75 + 0.25 * cos(i * 2.31)),
            0.64 - i * 0.049,
            0.89 + i * 0.027,
            i,
        )
        if i in (0, 6, 17, 25):
            strike(at, 0.119, 0.68 - i * 0.055, 1.5 - 0.02 * i, 0.129)
    cavity(13.556, 3.814, [42, 49, 54, 61, 64], 0.043, 0.393, 1.703, 0.448, 0.77, -0.51, 2)
    cavity(15.011, 2.761, [49, 54, 61, 68, 73], 0.025, 1.461, 0.554, 0.92, 0.89, 0.47, -1)
    induction_bass(15.833, 30, 0.739, 0.167, 0.43)
    cavity(17.684, 3.998, [37, 44, 52, 56, 61], 0.038, 0.834, 1.101, 0.613, 0.76, -1.08, 1)
    scrape(18.759, 0.528, 0.091, 0.47, 0.76)
    scrape(20.572, 0.486, 0.118, -0.55, 0.876)
    for i, at in enumerate([21.674, 22, 22.31, 22.61, 22.9, 23.13]):
        pan = sin(i * 2.16) * 0.735
        tone = 1.272 - 0.121 * i
        strike(at, 0.184 + (0.04 if i == 2 else 0), pan, tone, 0.264)
        scrape(at - 0.113, 0.117, 0.168, -pan, tone)
        if i in (0, 2, 4, 5):
            induction_bass(at, 35 if i < 3 else 30, 0.321, 0.181, 0.62)
    cavity(21.314, 2.741, [35, 42, 49, 59], 0.046, 0.534, 1.097, 0.94, 0.78, -0.32)
    cavity(23.714, 3.925, [42, 49, 57, 61], 0.041, 0.93, 1.1, 0.63, 0.65, 0.43, 0, 0.31)
    cavity(27.196, 3.166, [38, 45, 54, 61, 64], 0.053, 0.562, 0.82, 0.78, 0.81, 0.32, 1, 0.22)
    for i, at in enumerate(
        [23.991, 24.371, 24.63, 25.091, 25.441, 25.89, 26.391, 26.775, 27.218, 27.526, 27.88, 28.57, 29.314]
    ):
        pan = 0.56 * sin(i * 2.12)
        strike(at, 0.118 + 0.079 * cos(i * 1.54) ** 2, pan, 0.907 + 0.4 * sin(i * 1.36), 0.163)
        if i % 3 == 1:
            scrape(at - 0.061, 0.065, 0.137, pan, 1.35)
        if i in (0, 4, 6, 8, 9, 11):
            induction_bass(at, [30, 42, 35, 37, 30, 30, 37, 35, 33, 26, 26, 38, 33][i], 0.377, 0.182, 0.57)
