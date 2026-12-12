#pragma once
#include "wing.h"
namespace engraved {
constexpr float sx = .179f, earth = .352f, ring = earth * 6971 / 6371;
inline V pos(Plate& p, float x, float y) {
    return V{p.w * .5f + x * p.h, p.h * (.5f - y), 1};
}
inline void arcLine(Plate& p, V center, float r, float a, float b, V c, float w = 1) {
    int segments = clamp(int(abs(b - a) * r * 530), 4, 420);
    V start = center + cir(-a, r * p.h);
    for (int i = 1; i <= segments; i++) {
        V end = center + cir(-mix(a, b, i / float(segments)), r * p.h);
        p.line(start, end, c, w);
        start = end;
    }
}
inline void caption(Plate& p, int info, int note, float x, float y, float f, float size = 1) {
    if (f < .001f) return;
    float in = 1 - f;
    x += 14 * in;
    titles::write(p, info, x, y, V{.91f, .954f, 1} * f, size, -1);
    titles::write(p, note, x, y + 55 * size, vanilla * (.81f * sq(f)), size, -1, .69f * in);
}
inline void setup(Stage& s) {
    float t = s.t;
    float fl = 3.87f;
    float d = sqrtf(1.f + sq(fl / earth));
    float turn = .023f * (t - 44) + .081f * ez(47, 52, t);
    s.cam.aim(Z * fl, {}, 1);
    s.planet.set(s.w, fl, d, 0, 0, -.405f + turn, .55f, .421f, .87f * X - .12f * Z);
    s.planet.light = 1.11f;
    s.planet.stars = .35f;
    s.planet.starRoll = .121f + turn * .3f;
    s.exposure = .985f;
    s.grain = .57f;
    s.bloom = .121f;
    s.vignette = .26f;
    s.halation = .067f;
    s.param[8] = sx;
}
inline float theta(float t) {
    float a = mission::occulted_half_angle;
    return pi - a + (t - 46.68f) * (2 * a / 4.68f);
}
inline void annotate(Plate& p, const Stage& s) {
    float t = s.t;
    V C = pos(p, sx, 0);
    if (t < 44) {
        float f = wave(41.24f, 41.59f, 43.28f, 43.79f, t);
        if (f > .001f) {
            caption(p, 3, 4, 143, 301, f, 1.12f);
            titles::write(p, 5, 143, 415, V{.58f, .71f, .84f} * (.54f * f), .96f, -1);
            float a = sm(41.22f, 41.71f, t);
            V l{143 * p.k, 240 * p.k, 1};
            p.line(l, l + V{272 * p.k * a, 0, 0}, warm, f * .45f);
            p.disk(l + V{272 * p.k * a, 0, 0}, 3, vanilla * f * 2);
        }
        if (t < 43.17f) return;
    }
    float lineIn = ez(43.17f, 44.594f, t);
    float a = mission::occulted_half_angle, angle = theta(t);
    float leave = sm(51.41f, 52.03f, t);
    float r = ring;
    V white{.69f, .79f, 1};
    V cold{.121f, .44f, 1};
    float alpha = sm(43.34f, 43.98f, t);
    float inPlanet = sm(43.8f, 44.55f, t);
    // The array clears the frame as one line takes over. The light / dark boundaries are tangents.
    if (t < 44.55f) {
        for (auto& c : p.pix)
            c *= t < 44 ? sm(43.95f, 43.21f, t) : inPlanet;
    }
    float trans = sm(43.72f, 44.94f, t);
    float start = theta(43.89f);
    arcLine(p, C, r, start, start + tau * lineIn, white * (.32f * alpha));
    float swing = sm(44.25f, 46.52f, t);
    float fade = sm(51.86f, 51.03f, t);
    float path = sm(43.96f, 44.44f, t);
    V at = C + cir(-angle, r * p.h);
    float shade = sm(pi - a - .048f, pi - a + .042f, angle) * sm(pi + a + .042f, pi + a - .042f, angle);
    if (t > 43.7f) {
        for (float sign : {1.f, -1.f}) {
            float phi = pi + sign * a;
            V limb = C + cir(-phi, r * p.h);
            V l = C + cir(phi < pi ? -pi / 2 : pi / 2, earth * p.h);
            p.line(limb, mix(limb, l, swing), frost, .27f * fade * trans);
            p.line(limb, limb - X * (p.h * swing * .823f), frost, .12f * fade * trans);
            p.disk(limb, 3.3f, warm * (1.61f * trans * fade));
        }
        for (int j = 0; j < 360; j++) {
            float ang = tau * j / 360;
            bool big = j % 15 == 0;
            V d = cir(-ang, p.h);
            float shade2 =
                sm(pi - a - .004f, pi - a + .004f, ang) * sm(pi + a + .004f, pi + a - .004f, ang);
            float v = sm(0, .23f, lineIn - (j / 360.f) * .77f);
            V col = mix(vanilla, cold, shade2);
            p.line(C + d * (r + .013f), C + d * (r + (big ? .031f : .018f)), col,
                   (big ? .93f : .42f) * v * fade);
        }
        arcLine(p, C, r, pi - a, pi - a + swing * 2 * a, arc * trans * .68f * fade, 1.36f);
        for (int i = 0; i < 166; i++) {
            float u = i / 166.f;
            float ang = angle - .91f * u;
            float phase = sm(pi - a - .02f, pi - a + .02f, ang) * sm(pi + a + .02f, pi + a - .02f, ang);
            V c = mix(apricot, arc, phase);
            p.line(C + cir(-ang, r * p.h), C + cir(-ang + .91f / 166, r * p.h), c,
                   3.37f * sq(1 - u) * path * fade);
        }
        pin(p, at, 1.98f, 6.23f * alpha, mix(vanilla, spark, shade), .22f);
        p.disk(at, 12, white * (path * .6f));
        float ft = wave(44.17f, 44.77f, 46.21f, 46.62f, t);
        caption(p, 6, 7, 156, 421, ft, 1.08f);
        caption(p, 8, 9, 156, 608, ft, 1.08f);
        float maxTime = wave(46.73f, 47.14f, 51.19f, 51.65f, t);
        caption(p, 10, 11, 156, 421, maxTime, 1.08f);
        caption(p, 27, 28, 156, 608, sm(48.67f, 49.08f, t) * maxTime, 1.08f);
    }
    if (leave > 0) {
        float u = leave;
        V v = pos(p, 0, 0);
        V d = V{1.6f * p.h * u, 0, 0};
        V center = mix(at, v, u);
        p.line(center - d, center + d, vanilla, 12 * u);
        float r = (.005f + .035f * cube(u)) * p.h;
#pragma omp parallel for
        for (int j = 0; j < p.h; j++)
            for (int i = 0; i < p.w; i++) {
                float dist = sq((j - center.y) / r);
                float inside = sm(0, 1.4f, u * 1.73f - abs(i - center.x) / p.h * .25f);
                p.at(i, j) = p.at(i, j) * (1 - u) + V{1, .335f, .064f} * (inside * .462f / sq(1 + dist));
            }
    }
}
} // namespace engraved
