#pragma once
#include "post.h"
inline void pin(Plate& p, V at, float size, float power, V color = warm, float angle = 0) {
    if (at.z < 0 || power <= 0) return;
    p.disk(at, 3 * size, color * power);
    p.disk(at, 10 * size, color * (power * .098f));
    p.disk(at, 35 * size, color * (power * .0068f));
    p.disk(at, 135 * size, color * (power * .00056f));
    for (int j = 0; j < 8; j++) {
        V d = cir(angle + j * pi * .25f, size * p.k * (j % 2 ? 15 : 42));
        for (int i = 0; i < 16; i++) {
            float s = i / 16.f;
            p.line(at + d * s, at + d * (s + .0625f), color, power * size * .14f * pow4(1 - s));
        }
    }
}
inline void heavens(Plate& p, const Stage& s) {
    const Planet& e = s.planet;
    if (e.stars > .001f) {
        RNG rng{545654};
        float shade = e.stars;
        float turn = e.starRoll;
        for (int i = 0; i < 5300; i++) {
            V a = rz(turn) * V{rng.z() * 1.35f, rng.z() * 1.35f, 0};
            float r = rng.f(), b = rng.f();
            V loc{p.w * .5f + a.x * p.h, p.h * (.5f - a.y), 1};
            if (loc.x < 0 || loc.x >= p.w || loc.y < 0 || loc.y >= p.h) continue;
            if (p.z.at(loc.x, loc.y) < 1e6f) continue;
            if (e.active) {
                V d = e.beam(a.x - s.param[8], a.y);
                if (d.z < 0 && (d.x * d.x + d.y * d.y) * sq(e.distance) < 1.033f) continue;
            }
            float f = .31f + 1.43f * pow5(b);
            V c = mix(V{.5f, .73f, 1}, V{1, .72f, .47f}, r);
            float j = pow5(r) * .13f + powf(b, 16.f) * .24f + .02f;
            p.disk(loc, f, c * j * shade);
            if (i % 281 == 4) pin(p, loc, .52f, .21f * shade, c);
        }
    }
    if (e.flash > 0) {
        V d = e.local(e.sun);
        V sunp = e.project(e.sun * 1000000);
        V at{p.w * .5f + p.h * sunp.x, p.h * (.5f - sunp.y), 1};
        if (d.z > 0 || abs(sunp.y) > 1.5f || abs(sunp.x) > 1.8f) return;
        float A = e.flash;
        V color = e.flame;
#pragma omp parallel for schedule(static)
        for (int j = 0; j < p.h; j++)
            for (int i = 0; i < p.w; i++) {
                float dx = (i - at.x) / p.h, dy = (j - at.y) / p.h;
                float r = sqrtf(dx * dx + dy * dy);
                float r2 = dx * dx + dy * dy;
                float halo = 2.86f / (1 + 1402 * r2) + .081f / (1 + 8 * r2);
                float glint = gl(dy * 435) * g(dx * 3.7f) * .46f + .22f * gl(dy * 119) * g(dx * 6);
                float ring = .007f * gl(50 * (r - .223f));
                float disk = 12 * sm(.008f, .0048f, r);
                p.at(i, j) += (color * (halo + disk) + V{.48f, .61f, .96f} * (glint + ring)) * A;
            }
        pin(p, at, 5, 17 * A, color, .28f);
        V axis = V{p.w * .5f, p.h * .5f, 1} - at;
        p.disk(at + axis * 1.69f, 130, V{.006f, .015f, .02f} * A);
        p.disk(at + axis * .46f, 16, V{.011f, .012f, .007f} * A);
        p.disk(at + axis * 1.11f, 51, V{.04f, .015f, .005f} * A);
    }
}
