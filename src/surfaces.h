#pragma once
#include "stage.h"
namespace coatings {
inline V interference(float phase) {
    // Three wavelength samples over two reflection orders.
    V spectrum = {cosf(phase), cosf(phase - 2.094395f), cosf(phase - 4.1887902f)};
    spectrum = one * .545f + spectrum * .455f;
    return spectrum * spectrum + V(.031f);
}
struct Pattern {
    float wire, trace, opening, large, zone;
};
// A hierarchy of streets, memory arrays, logic blocks, narrow lanes
// and bond pads. Keep the layout anchored in wafer coordinates.
inline Pattern layout(float x, float y, float scale) {
    float ix = fract(x), iy = fract(y);
    float a = min(ix, 1 - ix), b = min(iy, 1 - iy);
    float edge = min(a, b);
    float row = floorf(iy * 9);
    float bank = ix < .223f || ix > .777f ? 1.f : 0.f;
    float u = (ix - .501f) * 7.21f;
    float v = (iy - .5f) * 8.85f;
    float pitch = bank ? 31 : 12;
    float block = min(abs(fract(u) - .5f), abs(fract(v) - .5f));
    float gate = sm(.014f, .049f, block);
    float lines = ::tri((bank ? ix : iy) * pitch + row * .16f);
    float pads =
        sm(.021f, .019f, edge) * sm(.003f, .005f, edge) * sm(.42f, .55f, ::tri(32 * (a < b ? iy : ix)));
    float cell = .31f + .39f * randf(int(floorf(u + 6) + 17 * floorf(v + 9))) + .2f * bank;
    float ras = sm(.724f, .76f, lines) * gate;
    float micro = sm(.68f, .77f, ::tri((bank ? iy : ix) * 119));
    float diag = sm(.75f, .84f, ::tri(34 * ix + 28 * iy));
    float logic = sm(0, .3f, block);
    float fine = (.21f * diag * logic + .39f * micro) * sm(22.f, 148.f, scale);
    float inside = sm(.023f, .029f, edge);
    float points = 1 - sm(.004f, .014f, abs(edge - .036f));
    float q = .42f + .57f * gate + .39f * ras * sm(9.f, 46.f, scale) + fine;
    float frame = points * .48f + pads;
    return {cell * q * inside + frame, .06f + bank * .2f + gate * .54f, 1 - inside, cell, bank};
}
void surface(const Stage& s, Mat& m, V p, V uv, V n, V d, V& emit, V& normal) {
    float t = s.t;
    if (m.kind == Liquid) {
        float r = root(p.x * p.x + p.z * p.z);
        float angle = atan2f(p.z, p.x);
        float u = angle - 1.67f * r + .93f * t;
        float q = r + .074f * sinf(4 * u) + .039f * sinf(9 * angle - 6 * r - 1.3f * t);
        float dr = r - s.param[7];
        float x = cosf(u) * r, z = sinf(u) * r;
        float f = fb2(x * 5 + t * .32f, z * 5, 4);
        float a = sin(q * 11 - 5.3f * t + f * 1.76f);
        float b = sin(q * 27 + 2.4f * t + f * 5.f);
        float rim = gl(dr * 21) * s.param[8];
        float heat = sm(-.44f, .74f, .51f * a + .21f * b + f * .47f);
        heat *= heat;
        float crack = g((f + b * .16f - a * .19f) * 91);
        float stream = gl((a + f * .83f) * 22) + .66f * g((b + .44f * a + .35f * f) * 49);
        float copperTrace =
            g((q * 7 + f * .024f - 1.11f * t - floorf(q * 7 + f * .024f - 1.11f * t) - .5f) * 88);
        float center = gl((r - .087f) * 3.3f) * sm(10.81f, 9.3f, t);
        normal = norm(n + V{noise(x * 48, z * 15), 0, noise(z * 37, x * 19)} * .018f);
        V core = mix(ember * 1.7f, honey * 2.3f, heat);
        core = core * (.007f + 2.1f * sq(heat) + 1.38f * crack + 1.28f * stream + 2.61f * copperTrace +
                       .76f * center);
        float temp = (1 - .91f * sm(.21f, 3.68f, r)) * (.85f - .36f * s.param[8]);
        float cool = sm(13.17f, 11.77f, t);
        emit = (core * temp + ember * (.001f + .076f * heat) + honey * (rim * 7.45f + g(dr * 8) * .219f)) *
               (cool * s.param[6]);
        m.albedo = mix(V{.27f, .26f, .24f}, V{.21f, .073f, .017f}, heat) * cool;
        m.rough = .076f + .12f * heat;
    } else if (m.kind == Boule) {
        float y = uv.y + m.a;
        float a = atan2f(uv.z, uv.x);
        float stria = noise(y * 280, a * .7f) + .54f * noise(615 * y, a * 4);
        float smooth = 1 - m.b;
        normal = norm(n + Y * ((.0049f * stria + noise(y * 117, 7) * .0033f) * smooth));
        float ld = sm(.77f, .0f, p.y) * s.param[6];
        m.albedo = mix(m.albedo * (.72f + .217f * stria * smooth), V{.87f, .89f, .92f}, m.b);
        m.rough = .127f + stria * .025f * smooth;
        float heat = 2.92f * gl((p.y - .092f) * 22) + .55f * g((p.y - .102f) * 4) + .054f * ld;
        emit = (honey * heat + ember * (heat * ld + .27f * ld)) * s.param[6];
    } else if (m.kind == Cut) {
        emit = warm * (m.a * 11.32f);
    } else if (m.kind == Wafer) {
        if (s.chapter == 3) p = V{uv.x, 1.53245f, uv.z};
        float u = uv.x, v = uv.z;
        float r = root(u * u + v * v);
        float incidence = sat(-dot(n, d)), falloff = sq(1 - incidence);
        float zone = 1 - sm(.661f, .667f, r);
        float sweep = (p.x * .83f + .39f * (p.y - 1.53f) - p.z * .76f);
        float x = sweep + .94f - 1.84f * sm(17.67f, 19.63f, t);
        float scan = sm(-.181f, .235f, -x) * sm(17.55f, 17.91f, t);
        float acc = sm(14.8f, 16.87f, t);
        float spec = .83f + 2.3f * (1 - incidence) + .47f * cosf(t * 1.72f);
        float g1 = 1.04f + sweep * 2.41f + 1.75f * cosf(.92f * t + 1.48f);
        float g2 = p.z * 2 + u * .91f + (p.y - 1.53f) * 1.6f - .56f * sin(t * 1.25f);
        float phase = 3.67f * spec + 2.49f * sweep + .43f * g2 + 1.12f * uv.z;
        V spectrum = interference(phase) * .77f + interference(-phase * 1.62f) * .223f;
        V tint = V(.032f) + frost * .11f + spectrum * (.63f + .49f * falloff);
        float scale = s.chapter == 3 ? 3219.f : s.h * .043f * s.cam.focal / (s.cam.eye - p).len();
        Pattern detail = layout(u / .042f, v / .04725f, scale);
        float cell = randf(int(floorf(u / .042f) + 47 * floorf(v / .04725f) + 1515));
        float lith = (.36f * cell + .81f * detail.wire) * (.54f + .46f * detail.large);
        float texture = mix(.3f + .09f * cell, lith, scan);
        float white = g(g1 * 4) + g((g1 - .44f) * 13) * .28f;
        float hot = g(g2 * 3.1f) + .23f * g(g2 * 12);
        float band = .025f + .161f * falloff + white * .74f + .097f * hot;
        V c = mix(tint, one, .11f) * ((.31f + texture) * band);
        c += tint * (g((g1 + .54f) * 3.5f) * .214f);
        c += frost * (.33f * white + .014f * detail.trace) * texture;
        c += mix(cyan, warm, detail.zone * .62f) * ((.032f + .058f * detail.large) * texture * scan);
        c += V{.93f, .54f, .27f} * (detail.opening * scan * .214f);
        c += mix(cyan, warm, .64f) *
             ((g(x * 121) * 1.3f + g(x * 13) * .39f) * wave(17.65f, 17.98f, 19.33f, 19.72f, t));
        float edge = gl((r - .673f) * 684);
        float iris = sm(19.52f, 20.88f, t);
        float prong = g((g1 - .296f) * 29);
        c += mix(warm, frost, .32f) * (prong * 1.89f * zone * (1 - scan));
        c *= 1 - .89f * iris;
        c += mix(V{.003f, .009f, .018f} + V{.042f, .091f, .134f} * lith, V{.335f, .167f, .043f},
                 detail.opening * .68f) *
             iris;
        emit = (c * zone * (.46f + .51f * acc) + frost * (edge * .45f + .021f * (1 - zone))) * m.b;
        m.albedo =
            mix(V(.19f), mix(V{.139f, .174f, .199f}, tint, .29f) * (.41f + .65f * texture), zone * m.b);
        m.rough = .109f + .064f * detail.wire * scan;
        m.albedo *= 1 - .932f * iris;
    }
}
} // namespace coatings
void Stage::material(Mat& m, V p, V uv, V n, V d, V& emit, V& normal) const {
    if (m.kind == Liquid || m.kind == Boule || m.kind == Cut || m.kind == Wafer)
        coatings::surface(*this, m, p, uv, n, d, emit, normal);
    if (m.kind == Die && m.a == 1) {
        float pixels = h * cam.focal / (p - cam.eye).len();
        emit = siliconprint::mask(*this, uv, pixels);
        float face = sm(31.05f, 31.78f, t);
        m.albedo *= face;
        emit *= 1.001f - .07f * face;
    }
    if (chapter == 3 && (m.kind == Metal || m.kind == Black)) {
        // Brush marks are much longer along a machined edge than across it.
        float a = dot(uv, V{1, .58f, .014f}), b = dot(uv, V{.0011f, .73f, 1});
        float satin = noise(a * 581, b * 21) * .64f + noise(a * 34, b * 286) * .36f;
        float fleck = noise(a * 1053, b * 881);
        m.rough += .02f * satin + .013f * fleck;
        m.albedo *= 1 + .105f * satin + .048f * fleck;
        normal = norm(n + V{satin * .005f, fleck * .004f, satin * .003f});
    }
    if (chapter == 4 && (m.kind == Metal || m.kind == Panel || m.kind == Black)) {
        float grain = noise(uv.x * 111, uv.z * 8 + uv.y * 83);
        float lamb = noise(uv.x * 38 + uv.y * 110, uv.z * 451);
        float glint = noise(uv.x * 812 + uv.y * 211, uv.z * 618);
        float u = grain * .083f + lamb * .074f + glint * .043f;
        float k = m.kind == Panel ? 1.f : .37f;
        m.albedo *= 1 + u * k;
        m.rough += u * .17f * k;
        normal = norm(n + V{grain, lamb, glint} * (.0041f * k));
        float scan = gl((p.x - 13.f * (t - 36.4f) + p.z * .42f) * 1.49f);
        emit = frost * (scan * .069f * k);
    }
    if (m.kind == Board) {
        float x = abs(uv.x), z = abs(uv.z);
        float q = fract(uv.x * 4.13f);
        float travel = z + .43f * min(.83f, abs(x - z * .46f));
        float trace = sm(.77f, .906f, ::tri(21 * travel)) * sm(.067f, .31f, q);
        float route = sm(.872f, .99f, ::tri(12 * x)) * sm(.011f, .17f, fract(z * 2.1f));
        m.albedo += V{.067f, .069f, .041f} * (trace + .64f * route);
        float front = x - 10 * (t - 34.5f) + z * .48f;
        emit = honey * (gl(front * 2.14f) * (.48f * trace + route * .286f) * sm(34.19f, 34.6f, t));
    }
    if (m.kind == Lane) {
        float x = m.a == 0 ? p.x : p.z;
        float front = m.a == 0 ? 27.83f + .069f * m.b : 28.59f + .065f * m.b;
        float q = (t - front) * 12.7f - x;
        float current = gl(q * 2.44f) + sm(0, .33f, q) * g(q * .56f) * .36f;
        float wake = sm(27.38f, 28.93f, t) * (.5f + .5f * sinf(m.b * 14.7f));
        float top = abs(dot(n, Y));
        emit = cyan * ((3.9f * current + .077f * wake) * (.21f + .79f * top));
        if (t < 27.12f) emit *= sm(26.82f, 27.12f, t);
    }
}
