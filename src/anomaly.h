#pragma once
#include "basin.h"
#include "plume.h"
#include "font.h"
namespace valley {
// The pixel at the centre of the instrument is registered to the clearing,
// even as the camera cranes and rolls through the view.
inline void brackets(Plate& p, V mid, float r, float h, V c, float w) {
    for (int y : {-1, 1})
        for (int x : {-1, 1}) {
            V a = mid + V{r * x, r * y, 0} * p.k;
            p.line(a, a - X * (h * x * p.k), c, w);
            p.line(a, a - Y * (h * y * p.k), c, w);
        }
}
inline void spectrometer(Plate& p, const Stage& s) {
    float t = s.t;
    V pt = p.project(s.cam, s.aux[0]);
    float scale = sm(134.68f, 137.872f, t);
    const int size = max(2, int(9.42f * p.k + .5f));
    float rmax = root(sq(p.w * .55f) + sq(p.h * .6f));
    int ax = round(pt.x - (size - 1) * .5f), ay = round(pt.y - (size - 1) * .5f);
    float lock = sm(135.51f, 135.71f, t);
    float bright = hit(t, 135.65f, .37f) + hit(t, 137.08f, .34f) * .64f;
    V amber = V{2.41f, .374f, .025f} * (1 + .69f * bright);
    float reveal = ez(137.861f, 139.39f, t);
    int n = p.w / size + 5, m = p.h / size + 5;
    float sweep = (t - 134.11f) / 1.319f;
#pragma omp parallel for schedule(static)
    for (int b = -m; b <= m; b++) {
        int top = ay + b * size;
        if (top >= p.h || top <= -size) continue;
        for (int a = -n; a <= n; a++) {
            int left = ax + a * size;
            if (left >= p.w || left <= -size) continue;
            int i0 = max(0, left), j0 = max(0, top), i1 = min(p.w, left + size), j1 = min(p.h, top + size);
            float val = 0, alt = 0;
            float x = (left + size * .5f) / p.w, y = (top + size * .5f) / p.h;
            float grain = randf(U(1517 * a + 199031 * b));
            float seed = randf(U(397087 * a + 287 * b + 41));
            float scan = sweep - (x * .745f + (1 - y) * .211f) + .071f * (grain - .5f);
            float r = root(sq(float(a)) + sq(float(b)));
            float iris = (r * size / rmax + .043f * (seed - .5f) + .022f) - 1.24f * reveal;
            float u = sm(-.056f, .069f, scan) * sm(-.091f, .014f, iris);
            if (u <= 0) continue;
            for (int j = j0; j < j1; j++)
                for (int i = i0; i < i1; i++) {
                    val += p.at(i, j).lum();
                    alt += p.z.at(i, j);
                }
            float norm = 1.f / ((i1 - i0) * (j1 - j0));
            val *= norm;
            alt *= norm;
            V view =
                s.cam.front + (s.cam.right * ((x - .5f) * p.w / p.h) + s.cam.up * (.5f - y)) / s.cam.focal;
            V pos = s.cam.eye + view * alt;
            float terrain = noise(pos.x * .043f, pos.z * .043f);
            float branch = sat((pos.y - 291.f) * .021f + .04f);
            float heat = sat(.065f + root(max(.0f, val - .009f)) * 1.926f + .107f * branch +
                             .121f * terrain + .05f * seed);
            V c = mix(V{.001f, .004f, .008f}, V{.039f, .092f, .148f}, powf(heat, 2.06f));
            c += V{.171f, .348f, .417f} * (.45f * pow5(heat));
            c += V{.141f, .20f, .21f} * (.57f * sm(.782f, .932f, heat));
            float mask = expf(-r * r / 1321.f);
            c *= .69f + .374f * mask;
            // A very small connected set of outliers. Residuals fall off
            // on the cool side. Keep the extreme range for these samples.
            float f = sq((a + .341f * b) / 1.5f) + sq((b - .214f * a) / 1.11f);
            float residual = expf(-f * (1.37f - .623f * scale)) * (.51f + .92f * grain);
            float energy = sm(.068f, .552f, residual);
            c += amber * (lock * energy);
            c += V{.7f, .643f, .24f} * (lock * sm(.59f, .92f, residual));
            float glint = gl((scan - .013f) * 35.f) * (.42f + .58f * grain) * sm(135.6f, 135.35f, t);
            float ring = gl((iris - .028f) * 48) * sm(137.87f, 138.53f, t);
            c += V{.372f, .766f, .852f} * (glint * .534f + ring * .388f);
            for (int j = j0; j < j1; j++)
                for (int i = i0; i < i1; i++) {
                    float fill = 1.f - (i == left || j == top ? .143f : 0);
                    p.at(i, j) = mix(p.at(i, j), c * fill, u);
                }
        }
    }
    V cold{.517f, .807f, .961f};
    float ui = wave(134.059f, 134.44f, 137.97f, 138.46f, t);
    float change = sm(134.331f, 134.64f, t);
    titles::write(p, 18, 145, 940, cold * (ui * (1 - change)), 1, -1);
    titles::write(p, 19, 145, 940, V{.835f, 1.f, 1.11f} * (ui * change), 1, -1);
    float matte = sm(134.27f, 135.28f, t) * sm(138.44f, 137.717f, t);
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 3; j++) {
            V pos = V{192 + 384.f * i, 156 + 384.f * j, 1} * p.k;
            if (i == 2 && j == 1) continue;
            if (i == 0 && j == 2) continue;
            V mark = cold * (matte * .31f);
            p.line(pos - X * (6 * p.k), pos + X * (6 * p.k), mark, 1);
            p.line(pos - Y * (6 * p.k), pos + Y * (6 * p.k), mark, 1);
        }
    for (int i : {-1, 1})
        for (int j : {-1, 1}) {
            V corner = V{960.f + i * 875.f, 540.f + j * 459.f, 1} * p.k;
            p.line(corner, corner - X * (i * p.k * 33), cold * ui, 1.2);
            p.line(corner, corner - Y * (j * p.k * 33), cold * ui, 1.2);
        }
    float focus = wave(135.432f, 135.642f, 138.22f, 138.593f, t);
    float snap = ez(135.419f, 136.247f, t);
    float radius = mix(322.f, 64.f, snap) + scale * 12 + reveal * 643;
    brackets(p, pt, radius, 17 + 22 * (1 - snap), mix(cold, V{1.1f, .691f, .293f}, snap) * focus, 1.372f);
    p.disk(pt, 62, amber * (.058f * lock * (1 - 6 * min(reveal, 1.f / 6.f))));
}
inline void anomaly(Plate& p, const Stage& s) {
    if (s.t >= 138) wildfire(p, s);
    if (s.t < 139.38f) spectrometer(p, s);
}
} // namespace valley
