#pragma once
#include "hardware.h"
inline float seam(float j, float thickness, float pixel) {
    float d = abs(j - roundf(j));
    return mix(sat(thickness * 2), sat(.5f + (thickness - d) / (pixel + .0001f)), sm(.99f, .43f, pixel));
}
inline void siliconCell(const Stage& s, Mat& m, V p, V uv, V d, V n, V& e, V& N) {
    float t = s.t;
    float v = abs(dot(d, n));
    float w = (s.cam.eye - p).len() / (s.cam.focal * s.h);
    float px = w / (.25f + .76f * v);
    float x = uv.x, y = uv.y;
    float a = x * (7 / 2.315f), b = y * (24 / 6.75f);
    float x0 = floorf(a), y0 = floorf(b);
    float id = randf(U((x0 + 100) * 4891 + (y0 + 83) * 113 + m.a * 4532));
    float coarse = randf(U((floorf(a * .5f) + 233) * 628 + (floorf(b / 8) + 76) * 97 + m.a * 55));
    float wgt = sm(.28f, .021f, px);
    float grain = (id - .5f) * .26f * wgt + (coarse - .5f) * .39f;
    float cell = seam(a, .015f, px * 3), row = seam(b, .012f, px * 3.5f);
    float lane = seam(a * 2, .016f, px * 6);
    float etch = seam(b * 29, .087f, px * 105);
    float gap = max(cell, row);
    gap =
        max(gap, sat(.5f + (.104f - abs(a - roundf(a)) - abs(b - roundf(b))) / (.001f + 3.3f * px)) * wgt);
    float scint = dot(s.solar, reflect(d, n));
    float ray = sin(6.2f * v + grain + uv.x * .23f + m.a * .2f);
    float theta = sin(v * 13 + grain + y * .24f + 3);
    float color = sat(.41f + grain + .32f * ray + .14f * theta);
    V glass = mix(V{.048f, .022f, .125f}, V{.009f, .097f, .237f}, color);
    glass += V{.045f, .012f, .064f} * sq(theta);
    float gleam = sat(gl((scint - .979f) * 53) + g((scint - .89f) * 39) * .48f);
    glass = mix(glass, V{.073f, .18f, .38f}, gleam);
    m.albedo = glass * (1.11f + grain + .27f * etch);
    m.albedo = mix(m.albedo, blueiron.albedo * .39f, gap);
    m.albedo += V{.47f, .364f, .215f} * (.36f * lane + .187f * gap);
    m.kind = Die;
    m.rough = .199f + .10f * grain;
    float sweep = 0;
    if (t > 32 && t < 44) {
        if (t < 37.75f)
            sweep = gl((t - 36.45f - p.x * .025f - .008f * p.y) * 5);
        else {
            float head = 38.36f + .114f * (p.x - 21.87f) + .059f * (p.y + 5.55f);
            sweep = gl((t - head) * 7.88f) + gl((t - 39.44f + (p.x - 21.87f) * .037f - .049f * p.y) * 12);
        }
        if (t > 40.5f) sweep += gl((abs(p.x) - (t - 40.5f) * 22.5f + .45f * p.y) * .39f);
    }
    float beam = sweep * (.4f + lane * 1.4f + gap * .4f + etch * .92f) * (.57f + grain);
    float contact = seam(a * 2, .022f, px * 6);
    float finger = seam(b * 24, .046f, px * 85.f);
    float track = seam(b * 4, .015f, px * 14);
    float micro = sm(.021f, .002f, px);
    float mark = (.22f + .78f * contact) * track;
    float ring = sm(.55f, .021f, abs(uv.x - roundf(uv.x)) * .74f);
    float body = (.26f + .37f * pow4(1 - v)) * (.49f + .51f * s.power);
    float stain = .9f + .16f * noise(x * 31, y * 16) + .08f * noise(x * 216, y * 118);
    float wave = sin(scint * 15 + 1.76f * color + 3 * s.t * .02f);
    V light = mix(V{.02f, .044f, .11f}, V{.108f, .236f, .55f}, .65f + .28f * wave);
    m.albedo *= 1.f - .39f * micro;
    e = glass * body * (1 - .91f * gap) + vanilla * (beam * .47f * (.64f + micro * lane * 4.81f)) +
        light * (gleam * s.power * .18f * (1 + grain));
    e += V{1, .778f, .425f} * ((.095f * contact + .035f * finger + .116f * mark + .58f * mark * contact) *
                               (.66f + .48f * micro) * stain);
    if (t > 37.74f && t < 40.78f) {
        float dx = p.x + .084f * p.y + .016f * x - ((t - 37.92f) * 5.43f + 20.3f);
        float glow = gl(dx * 6.22f);
        e += mix(V{1, .288f, .041f}, warm, ring) * glow * micro *
             (.18f + .92f * finger + .957f * contact + .23f * track);
        e += vanilla * (.035f * gl(dx * .63f) + .79f * gl((dx - .63f) * 143) * micro);
    }
    if (t > 100.f) {
        m.albedo *= .63f;
        e *= .461f;
        m.rough += .031f;
        float gild = gl((scint - .9987f) * 442);
        e += V{1, .757f, .506f} * (.234f * gild * (.73f + coarse));
    }
    N = norm(n + V{grain * .011f, grain * .012f, .0005f});
}
inline void foilMetal(Mat& m, V p, V uv, V n, V& N) {
    float a = uv.x + .357f * uv.y + .076f * uv.z, b = uv.y - .44f * uv.z;
    float f = noise(a * 13, b * 6), r = noise(a * 55 - f * 2, b * 35), k = noise(a * 166, b * 77);
    float pleat = sin(38 * a - 19 * b + 3 * f);
    float ripple = sin(39 * b + pleat + r * .33f);
    V fold = V{ripple + .37f * k, pleat + .58f * r, .83f * f - .21f * r};
    N = norm(n + fold * (.27f + .116f * abs(f)));
    m.rough = .259f + .11f * r;
    m.albedo *= .83f + .25f * ripple + .15f * k;
    m.kind = Metal;
}
