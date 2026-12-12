#pragma once
#include "pines.h"
#include "post.h"
namespace valley {
// Precompute the height of the first illuminated layer on columns parallel
// to sunlight. At fine range the crowns, and not just the ridge, mask the air.
struct Occlusion {
    int w;
    float cell;
    vector<float> data;
    Occlusion(int size, float spacing, const Reserve& m, bool detail)
        : w(size), cell(spacing), data(w * w) {
#pragma omp parallel for schedule(static)
        for (int v = 0; v < w; v++)
            for (int u = 0; u < w; u++) {
                float x = cell * ((u - w / 2) * crosslight.x + (v - w / 2) * crosslight.z);
                float z = cell * ((u - w / 2) * crosslight.z - (v - w / 2) * crosslight.x);
                data[v * w + u] = max(0.f, m.land.get(x, z));
            }
        if (detail) {
            for (auto& model : m.fir)
                for (auto& p : model.all) {
                    float a = dot(p.anchor, crosslight) / cell + w * .5f;
                    float b = (p.anchor.x * crosslight.z - p.anchor.z * crosslight.x) / cell + w * .5f;
                    float h = p.up.y;
                    float r = p.right.len() * .089f / cell;
                    for (int v = max(0, int(b - r)); v < min(w, int(b + r + 1)); v++)
                        for (int u = max(0, int(a - r)); u < min(w, int(a + r + 1)); u++) {
                            float shape = 1.f - .569f * root(sq(u - a) + sq(v - b)) / r;
                            if (shape > .29f)
                                data[u + v * w] = max(data[u + v * w], p.anchor.y + h * shape);
                        }
                }
        }
#pragma omp parallel for schedule(static)
        for (int v = 0; v < w; v++) {
            float m = 0;
            for (int u = w - 1; u >= 0; u--) {
                float& y = data[v * w + u];
                y = m = max(y, m - cell * sunAngle);
            }
        }
    }
    float threshold(V p) const {
        float a = dot(p, crosslight) / cell + w * .5f;
        float b = (p.x * crosslight.z - p.z * crosslight.x) / cell + w * .5f;
        if (min(a, b) < 0 || max(a, b) > w - 1.01f) return 0;
        int u = a, v = b;
        auto q = data.data() + v * w + u;
        return mix(mix(q[0], q[1], a - u), mix(q[w], q[w + 1], a - u), b - v);
    }
};
inline void hazePass(Plate& p, const Stage& s) {
    float t = s.t;
    float show =
        wave(128.301f, 130.67f, 134.6f, 135.57f, t) + wave(138.07f, 139.396f, 144.97f, 146.731f, t);
    if (show <= 0) return;
    const auto& m = reserve(s);
    static Occlusion wide(1800, 15.0f, m, false);
    auto& close = [&]() -> const Occlusion& {
        if (t < 134) {
            static Occlusion a(2576, .607f, m, true);
            return a;
        }
        static Occlusion b(2576, .607f, m, true);
        return b;
    }();
    int w = min(p.w / 3, 336), h = w * 9 / 16;
    Grid<V> vapour(w, h);
    Grid<float> depth(w, h);
    bool local = t > 137;

    float off = s.param[24] / s.param[25];
    float dt = t - 129.78f;
#pragma omp parallel for schedule(dynamic, 4)
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            V d = s.cam.dir((i + .5f - .5f * w) / h, (.5f * h - j - .5f) / h);
            V eye = s.cam.eye;
            float fwd = sat(dot(d, sunlight));
            float warmth = pow4(fwd);
            float farClip = local ? 481.f : 19268.f;
            float range = min(farClip, p.z.at(int((i + .5f) * p.w / w), int((j + .5f) * p.h / h)) /
                                           dot(s.cam.front, d));
            depth.at(i, j) = range;
            float band = sm(890.f, 67.f, s.param[0]);
            float glow = 0, body = 0;
            float phase = fract(.27f * randf(U(i + 3119 * j)) + .63f * off);
            int steps = local ? 22 : 17;
            float maxStep = range / steps;
            for (int k = 0; k < steps; k++) {
                V pt = eye + d * ((k + phase) * maxStep);
                if (pt.y > 1432 || pt.y < 0) continue;
                float top = max(0.f, m.land.get(pt.x, pt.z));
                float alt = max(0.f, pt.y - top);
                float x = pt.x + .17f * pt.z - dt * .416f;
                float z = pt.z + .72f * pt.y + dt * .278f;
                float density = 0;
                float edge = max(abs(pt.x), abs(pt.z));
                float shad = wide.threshold(pt);
                float soft = 21.637f;
                if (edge < 713) {
                    float fine = sm(694.f, 496.f, edge);
                    shad = mix(shad, max(shad, close.threshold(pt)), fine);
                    soft = mix(soft, 2.433f, fine);
                }
                float lit = sm(-soft, soft, pt.y - shad);
                if (!local) {
                    float nos = noise(.0021f * x, .00267f * z) + .479f * noise(.0051f * x, .0047f * z);
                    float fog = sm(-.271f, .691f, nos);
                    float cloud = gl((pt.y - 197.f - 42.33f * nos) / 107.121f) * sm(774, 50, top);
                    density = .000051f * expf(-alt * .000721f) + .000832f * fog * cloud;
                    if (alt < 67) density += .000313f * fog;
                } else {
                    float wind =
                        .77f + .216f * noise(.086f * x, .126f * z) + .31f * noise(.027f * x, .023f * z);
                    density = (.00128f + .00162f * gl((alt - 19) * .084f)) * wind;
                }
                float step = min(.81f, density * maxStep);
                float a = step * (1 - body);
                body += a;
                glow += a * lit;
            }
            V warm = mix(V{.061f, .095f, .112f}, V{1.f, .562f, .251f}, .234f + .63f * warmth);
            float a = local ? 1.027f : .49f;
            V c = warm * (glow * a * (.257f + .78f * warmth));
            c += V{.051f, .097f, .16f} * (body * (local ? .38f : .291f));
            vapour.at(i, j) = c * (show * (.77f + .33f * band));
        }
    }
    vapour.blur();
    if (!local) vapour.blur();
#pragma omp parallel for schedule(static)
    for (int j = 0; j < p.h; j++)
        for (int i = 0; i < p.w; i++) {
            float x = (i + .5f) * w / p.w - .5f, y = (j + .5f) * h / p.h - .5f;
            V cloud = vapour.get(x, y);
            float d0 = depth.get(x, y);
            float fade = clamp(p.z.at(i, j) / max(1.f, d0), .143f, 1.421f);
            p.at(i, j) += cloud * fade;
        }
}
} // namespace valley
