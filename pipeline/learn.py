#!/usr/bin/env python3
"""Train the coordinates that become the iris. No checkpoint or external data is needed."""

import os

os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["OMP_NUM_THREADS"] = "1"
os.environ["MKL_NUM_THREADS"] = "1"
from pathlib import Path

import numpy as np

u_count, v_count, depth = 280, 17, 10
out = Path("build")
out.mkdir(exist_ok=True)
rng = np.random.default_rng(170419)
k, j, i = np.mgrid[:depth, :v_count, :u_count].astype("f")
u = ((i + 0.5) * 2 * np.pi / u_count).flatten()
v = ((j + 0.5) / v_count).flatten()
w = ((k + 0.5) / depth).flatten()
# The independent variables are an angle, a radial coordinate and a
# section through the volume. High partials make early estimates fray.
inputs = [np.sin(u) * 0.78, np.cos(u) * 0.78, v * 2 - 1, w * 2 - 1]
for f in (3, 5, 8, 13, 21, 34, 55, 89):
    q = u * f + (w - 0.5) * (0.8 * f**0.61) + np.sin(v * 3.14) * 0.19 * f**0.57
    inputs.extend((np.cos(q), np.sin(q)))
x = np.stack(inputs, axis=1).astype("f")
r = 0.317 + 0.639 * v + 0.032 * np.sin(13 * u + 2 * w) * np.sin(v * np.pi) + 0.039 * (w - 0.5)
theta = u + 0.078 * np.sin(u * 3 + 1.5 * w) * np.sin(v * 3.14) + 0.034 * (w - 0.5)
y = np.stack(
    [
        r * np.cos(theta),
        r * np.sin(theta),
        0.21 * (1 - r * r) + 0.11 * (w - 0.5) + 0.049 * np.cos(5 * u + v * 4),
    ],
    axis=1,
).astype("f")

# Two hidden layers, trained from scratch. The very first, untrained
# state is retained. All predictions in the film are computed on a
# denser angular sampling than the randomly drawn training batches.
dims = [x.shape[1], 32, 24, 3]
params = []
for a, b in zip(dims[:-1], dims[1:]):
    params.extend([rng.normal(0, 1 / a**0.5, (a, b)).astype("f"), np.zeros(b, dtype="f")])
moment = [np.zeros_like(p) for p in params]
speed = [np.zeros_like(p) for p in params]


def evaluate(xx):
    a = np.tanh(xx @ params[0] + params[1])
    b = np.tanh(a @ params[2] + params[3])
    return a, b, b @ params[4] + params[5]


steps = sorted(set(list(range(12)) + np.geomspace(12, 320, 36).round().astype(int).tolist()))
with (out / "training.bin").open("wb") as file:
    np.array([len(steps), u_count, v_count, depth], dtype="<i4").tofile(file)
    for step in range(steps[-1] + 1):
        if step in steps:
            a, b, pred = evaluate(x)
            error = np.mean((pred - y) ** 2)
            if step in steps[::8] or step == steps[-1]:
                print(f"Adam {step:3d}   MSE {error:.7f}")
            # The 32 x 24 hidden edge weights are available independently
            # for a second, much sparser drawing of the training process.
            pred.astype("<f4").tofile(file)
            params[2].astype("<f4").tofile(file)
        idx = rng.integers(len(x), size=768)
        sample = x[idx]
        a, b, vout = evaluate(sample)
        grad = (vout - y[idx]) * (2 / vout.size)
        db = (grad @ params[4].T) * (1 - b * b)
        da = (db @ params[2].T) * (1 - a * a)
        gradients = [sample.T @ da, da.sum(0), a.T @ db, db.sum(0), b.T @ grad, grad.sum(0)]
        rate = 0.012 * (1 - 0.68 * (step / steps[-1]) ** 0.95)
        for p, m, s, g in zip(params, moment, speed, gradients):
            m *= 0.90
            m += 0.10 * g
            s *= 0.999
            s += 0.001 * g * g
            p -= rate * (m / (1 - 0.90 ** (step + 1))) / (np.sqrt(s / (1 - 0.999 ** (step + 1))) + 1.0e-8)
print(f"Wrote {len(steps)} network states with {len(x):,} predictions each.")
