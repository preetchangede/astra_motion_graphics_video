"""Quartz modes, glass reeds, tensioned metal, granular and electromagnetic voices."""

from math import pi

import numpy as np
from console import SR, TAU, add, ads, band, cos, exp, filt, pitch, rng, sin, smooth, time


def crystal(at, n, amp=0.15, decay=1.4, pan=0, soft=0.18, order=0, room=0.38):
    f = pitch(n)
    t = time(decay * 1.88 + 0.013)
    # Uncut quartz is inharmonic. The same ratios approach whole
    # numbers over the course of the film.
    modes = np.array([1, 2.004, 2.768, 4.101, 5.418, 7.81, 10.981, 14.02, 17.67])
    modes += (np.round(modes) - modes) * order
    raw = np.zeros_like(t)
    for i, ratio in enumerate(modes):
        if f * ratio > 15900:
            break
        dur = decay / (1 + 0.237 * i)
        weight = [0.729, 0.481, 0.285, 0.238, 0.219, 0.142, 0.12, 0.072, 0.048][i]
        drift = 0.013 * sin(TAU * t * (2.741 + 0.28 * i)) + 0.00084 * sin(TAU * t * 11)
        fm = (0.121 + 0.092 * i) * exp(-t * 32) * sin(TAU * f * t * (1.429 + i * 0.041))
        off = 1 + rng.uniform(-0.00056, 0.00054) * (1 - order * 0.72)
        phase = TAU * ratio * f * off * t + drift + fm
        raw += weight * exp(-t * (3.72 / dur)) * sin(phase) * exp(-i * soft * 0.37)
    raw *= ads(t, 0.00064 + soft * 0.024, min(0.082, decay * 0.24))
    add(at, raw, amp, pan, "glass", 0.31, room * 1.341)


def reed(at, n, amp=0.105, duration=1.0, pan=0, tone=0.7, echo=0.4):
    # Tuned phase modulation. An increasingly soft hammer becomes a
    # smooth electronic carrier. Dotted after-images are band-limited.
    f = pitch(n)
    t = time(duration)
    env = exp(-t * 3.37 / duration) * ads(t, 0.0023, 0.041)
    mod = exp(-t * 9.3 / duration) * (2.39 * tone + 0.074)
    wave = TAU * t * f + 0.032 * sin(TAU * t * (3.1 + f * 0.0028))
    raw = sin(wave + mod * sin(2.005 * wave + 0.32))
    raw += 0.225 * sin(2.0037 * wave + 0.74 * mod * sin(1.5 * wave) + 0.97)
    raw += 0.103 * sin(3.014 * wave + 0.12) * exp(-t * 7.4 / duration)
    raw *= env
    add(at, raw, amp, pan, "voice", 0.076, 0.389)
    if echo:
        cloud = filt(raw, 2950, "low")
        add(at + 0.375, cloud, amp * 0.453 * echo, -0.62 * pan - 0.21, "voice", 0, 0.251)
        add(at + 0.626, cloud, amp * 0.247 * echo, 0.7 * pan + 0.13, "voice", 0.19, 0.34)


def veil(at, dur, notes, amp=0.097, attack=0.587, release=0.691, brightness=0.58, drift=0):
    # Two small detuned bowed ensembles. Vibrato, formant and sweep are
    # independent for every voice. No sampled instrumental material.
    t = time(dur)
    for i, n in enumerate(notes):
        f = pitch(n)
        target = drift if np.isscalar(drift) else drift[i]
        rate = rng.uniform(0.19, 0.45)
        phi = rng.uniform(-pi, pi)
        a = amp * (1 - 0.043 * i) / len(notes) ** 0.446
        for sign in (-1, 1):
            warp = 1.04 * rng.uniform(0.6, 1.41)
            attack_i = attack * rng.uniform(0.73, 1.33)
            env = ads(t, attack_i, release * warp)
            env *= 0.84 + 0.16 * sin(TAU * rate * t + phi + 0.47 * sign)
            phase = TAU * t * f * (1 + sign * 0.00179 * warp)
            phase += 0.276 * sin(TAU * (rate * 1.29) * t + phi) + 0.057 * sin(TAU * t * 4.26 + sign * phi)
            if target:
                bend = smooth(0.41, 0.93, t / dur)
                phase += TAU * np.cumsum(bend * (pitch(n + target) - f)) / SR
            pressure = 0.61 + 0.28 * sin(TAU * 0.214 * t + phi) + 0.15 * sin(3.41 * t + phi)
            wave = sin(phase + 0.078 * pressure * sin(phase * 3.001))
            wave += brightness * (0.542 * sin(phase * 2 + 0.38) + 0.22 * sin(phase * 3 + 0.21) * pressure)
            wave += (
                brightness**2
                * (0.22 * sin(4.003 * phase + 1.2) + 0.123 * sin(5.003 * phase - 0.32))
                * pressure
            )
            wave += (
                brightness**3
                * (0.106 * sin(7.001 * phase - 0.68) + 0.079 * sin(9.0013 * phase + 0.62))
                * pressure
            )
            add(at, wave * env, a * 0.619, 0.36 * sign + 0.258 * sin(i * 4.83), "harmony", 0.06, 0.324)


def root(at, n, dur, amp=0.22, attack=0.047, release=0.27, edge=0.31, bend=None, pulse=0.0):
    t = time(dur)
    f = pitch(n)
    hz = f
    if bend is not None:
        hz = f + (pitch(bend) - f) * smooth(0.54, 0.965, t / dur)
    phase = TAU * (np.cumsum(hz) / SR if np.ndim(hz) else hz * t)
    phase += 0.07 * sin(t * 3.1) + 0.31 * (1 - exp(-t * 41))
    pressure = 0.31 + 0.69 * exp(-t * 6.11 / dur)
    carrier = sin(phase) + edge * (sin(phase * 2 - 0.14) * 0.76 + 0.24 * sin(phase * 3.002 + 0.54))
    carrier += (
        edge
        * pressure
        * (0.241 * sin(5 * phase + 0.74) + 0.122 * sin(7 * phase - 0.8) + 0.078 * sin(9 * phase))
    )
    x = np.tanh(carrier * (1 + edge * 0.74))
    x *= ads(t, attack, min(release, dur * 0.5))
    if pulse:
        x *= 1 - pulse * (0.5 + 0.5 * cos(TAU * (t * 2 + 0.031 * sin(7 * t)))) ** 5
    add(at, x, amp, 0, "root", 0, 0)


def tick(at, amp=0.04, pan=0, dur=0.028, f=5127, wood=0.25, bus="detail"):
    t = time(dur)
    freq = TAU * f * t
    raw = 0.49 * sin(freq + 1.77 * (1 - exp(-t * 800))) + 0.39 * sin(freq * 1.419 + 0.7)
    raw += wood * sin(freq * 0.371 + 0.53) * exp(-t * 67)
    raw += band(t, 2260, min(17200, 1.55 * f + 3100)) * 0.92
    add(
        at,
        raw * exp(-t * 6.9 / dur) * ads(t, 0.000168, min(dur * 0.29, 0.0041)),
        amp,
        pan,
        bus,
        0.262,
        0.129,
    )


def pressure(at, n=30, amp=0.25, tail=0.66, edge=0.36, pan=0):
    # A damped membrane with an independent industrial contact.
    t = time(tail)
    f = pitch(n)
    p = TAU * f * (t + (0.0182 + 0.006 * edge) * (1 - exp(-121 * t)) + 0.012 * (1 - exp(-21 * t)))
    body = sin(p) + 0.16 * sin(2.011 * p - 0.17) + edge * 0.29 * sin(3.063 * p + 0.49) * exp(-t * 29)
    body = np.tanh(1.3 * body)
    body *= ads(t, 0.00137, 0.041) * exp(-5.51 * t / tail)
    add(at, body, amp, 0, "body", 0, 0.012)
    strike = band(t, 183, 1301 + 3200 * edge)
    transient = exp(-151 * t) * strike + sin(4741 * t**0.91) * exp(-253 * t) * 0.35
    add(at, transient * ads(t, 0.00034, 0.012), amp * edge, pan, "body", 0.22, 0.07)


def mechanism(at, amp=0.18, pan=0, pitchscale=1, dry=0.34, clamp=True):
    # Tool stroke, four near-simultaneous mode groups, then a different
    # response of the mounting plate as the mechanism seats.
    t = time(0.266 / pitchscale)
    s = t * pitchscale
    noise = band(t, 380 * pitchscale, 6400)
    raw = np.zeros_like(t)
    for f, w, tau in [
        (237, 0.342, 0.026),
        (587, 0.247, 0.019),
        (779, 0.165, 0.031),
        (1471, 0.257, 0.041),
        (2287, 0.175, 0.019),
        (3266, 0.224, 0.033),
        (5260, 0.128, 0.014),
    ]:
        ang = TAU * f * s * rng.uniform(0.947, 1.046)
        raw += w * sin(ang + 0.13 * noise) * exp(-s / tau * (1 + 0.6 * dry))
    raw += 1.083 * noise * exp(-s * 137)
    add(at, raw * ads(t, 0.00047, 0.014), amp, pan, "body", 0.188, 0.104)
    if clamp:
        gap = rng.uniform(0.0073, 0.0191) / pitchscale
        spring = sin(7830 * s + 1.17 * noise) * exp(-s * 114) + 0.62 * noise * exp(-s * 174)
        add(at + gap, spring * ads(t, 0.00019, 0.004), amp * 0.51, pan - 0.083, "detail", 0.199, 0.072)
        tick(at - 0.0088, amp * 0.226, pan + 0.141, rng.uniform(0.011, 0.028), rng.uniform(3900, 7080))


def crack(at, amp=0.19, pan=0.0, big=0):
    # Cascading short shear events. A new crack uses a different family
    # of bands so the onset has shape even on small loudspeakers.
    for i in range(7 + int(26 * big)):
        p = rng.random()
        dt = rng.exponential(0.019 + 0.013 * big) if i else 0
        dur = rng.uniform(0.0037, 0.038) * (0.63 + 1.23 * big)
        t = time(dur)
        freq = rng.uniform(1640, 7640)
        out = band(t, freq * 0.55, min(16800, freq * 2.15))
        out += 0.53 * sin(TAU * t * freq + 2.16 * sin(TAU * t * freq * 0.312))
        env = ads(t, 0.000093, 0.001) * exp(-t * 6.21 / dur)
        add(
            at + dt,
            out * env,
            amp * (0.86 if i == 0 else 0.147 + 0.41 * p),
            pan + rng.normal() * 0.24,
            "detail",
            0.427,
            0.291,
        )
    if big:
        t = time(0.59)
        x = band(t, 89, 973)
        g = band(t, 2440, 7860)
        raw = (x * exp(-t * 17.32) + g * exp(-t * 56.34)) * ads(t, 0.00041, 0.05)
        add(at, raw, amp * 1.51, 0, "body", 0.224, 0.12)
        pressure(at, 30, 0.441, 0.934, 0.76)


def spray(at, dur, count, amp=0.032, flow=0, kind=0, pan=0, width=0.99):
    # A cloud of grains read from a struck glass tone and a noisy
    # contact microphone. Count, travel direction and pitch are separate.
    for _ in range(count):
        u = rng.random()
        if flow < 0:
            u = u ** (1 + abs(flow))
        if flow > 0:
            u = 1 - (1 - u) ** (1 + flow)
        pos = rng.uniform(-1, 1)
        size = rng.uniform(0.0028, 0.061)
        t = time(size)
        scale = rng.uniform(0.68, 1.24)
        f = (
            rng.choice([932, 1141, 1476, 2317, 3215, 5543, 6982]) * scale
            if kind == 0
            else pitch(rng.choice([66, 73, 80, 85, 90, 97, 102])) * rng.uniform(0.993, 1.007)
        )
        ph = TAU * f * t
        grain = sin(ph + 1.691 * sin(ph * 1.657) * exp(-81 * t))
        grain += 0.61 * sin(ph * 1.812) + 0.369 * rng.normal(size=len(t))
        env = exp(-t * 5.83 / size) * ads(t, 0.00066 if kind == 0 else size * 0.1, size * 0.12)
        level = (0.34 + 0.66 * sin(pi * u) ** 0.47) * scale * (0.18 + 1.01 * rng.random() ** 3)
        add(at + dur * u, grain * env, amp * level, pan + width * pos, "detail", 0.155, 0.174)
