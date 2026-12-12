#pragma once
#include "eclipse.h"
namespace coolant {
constexpr V ice{.024f, .48f, .9f}, lake{.014f, .611f, .66f};
constexpr float R = .58f;
inline V line(float u, float n) {
    float a = 3.22f;
    float x = (2 * u - 1) * a;
    float y = n * (.102f + .918f * ez(0, .308f, u) * ez(1, .69f, u));
    return V{x, y, .166f};
}
inline void build(Stage& s) {
    float t = s.t;
    float a = ez(69.87f, 73.35f, t);
    float k = ez(71.21f, 74.92f, t);
    float exit = sm(74.03f, 75.23f, t);
    float tilt = .312f + .78f * a - .41f * k;
    V at{mix(-3.195f, 3.22f, ez(70.28f, 74.968f, t)), .074f * sin(a * 4), .194f};
    float h = 2.01f + 1.14f * sin(a * pi) - .241f * a + 1.42f * k - 3.05f * ez(74.03f, 75.12f, t);
    V f = ry((mix(-.21f, .52f, k) + .35f * sm(70.96f, 70, t)) * (1 - exit)) * rx(-tilt * (1 - exit)) * Z;
    s.cam.aim(at + f * h * (2.41f - .89f * a), at, h, .13f + .47f * a - 1.07f * k + .61f * exit);
    s.cam.aperture = (4.33f + 15.71f * a) * (1 - exit);
    s.light.rotate = .81f - .47f * a - .57f * k;
    s.light.travel = -1.72f + a * 2;
    s.light.blade = 1.26f - 2.42f * sm(70, 75, t);
    s.light.fill = V{.12f, .54f, .92f};
    s.light.rim = V{1.01f, .48f, .21f};
    s.light.intensity = .83f;
    s.light.bounce = .17f;
    s.bloom = .119f;
    s.halation = .062f;
    s.dispersion = .41f;
    s.grain = .53f;
    s.exposure = .83f;
    s.contrast = 1.034f;
    for (float q : {-1.f, 1.f}) {
        s.box({0, q * 1.54f, -.04f}, {8.29f, .059f, .16f}, silver, .021f);
        s.box({0, q * 1.673f, -.04f}, {8.79f, .147f, .21f}, obsidian, .021f);
        s.box({0, q * 1.152f, .054f}, {4.116f, .109f, .147f}, nickel, .012f);
        s.box({0, q * 1.152f, .132f}, {4.059f, .021f, .019f}, brass, .005f);
        for (int j = 0; j < 24; j++) {
            float x = (j - 11.5f) * .315f;
            s.push({x, 1.374f * q, .143f}, rx(pi * .5f));
            nut(s, {}, .061f, j % 3 ? graphite : steel, 12);
            s.pop();
            s.box({x, 1.582f * q, .016f}, {.157f, .012f, .012f}, electrum);
        }
        s.push(V{q * 3.22f, 0, .159f}, rx(pi * .5f));
        s.cyl({}, .686f, .126f, ink, 82, .031f);
        s.cyl(Y * .071f, .648f, .091f, chrome, 82, .016f);
        s.cyl(Y * .119f, .605f, .036f, graphite, 82);
        s.cyl(Y * .145f, .572f, .032f, copper, 89, .014f);
        s.cyl(Y * .161f, .548f, .029f, obsidian, 96, .013f);
        s.cyl(Y * .181f, .487f, .031f, chrome, 96, .009f);
        s.cyl(Y * .198f, .465f, .019f, {Cooling, {.026f, .15f, .21f}, .166f, q}, 96);
        for (int i = 0; i < 13; i++)
            nut(s, xz(tau * i / 13, .612f) + Y * .132f, .033f, nickel);
        s.pop();
        for (int j = 0; j < 15; j++)
            s.box({q * (3.92f + .087f * j), 0, -.041f}, {.045f, 2.49f, .116f}, j % 3 ? graphite : firegold,
                  .012f);
    }
    for (float sign : {-1.f, 1.f}) {
        V root = Y * sign;
        for (int j = -28; j <= 28; j++) {
            V pos = root * 1.873f + X * (.138f * j);
            s.box(pos, {.097f, .192f, .138f}, slate, .009f);
            for (float side : {-1.f, 1.f})
                s.box(pos + Y * (side * .082f), {.102f, .041f, .155f}, silver, .005f);
            s.box(pos + Y * sign, {.027f, 1.701f, .012f}, copper);
            s.box(pos + Y * (1.32f * sign) + X * .046f, {.014f, 1.93f, .012f}, ink);
        }
    }
    s.box({0, 0, -.16f}, {12, 8, .22f}, graphite, .016f);
    s.box({0, 0, -.017f}, {8.233f, 2.98f, .18f}, blueiron, .058f);
    s.box({0, 0, .048f}, {7.883f, 2.62f, .112f}, nickel, .04f);
    s.box({0, 0, .096f}, {7.784f, 2.21f, .085f}, ::pitch, .019f);
    for (int i = 0; i < 24; i++) {
        float f = (i - 11.5f) / 12;
        for (float z : {-1.f, 1.f}) {
            auto rail = [&](float u) {
                float rise = .074f * sm(.31f, .48f, abs(u - .5f));
                return line(u, f + z * .036f) + V{0, 0, rise};
            };
            sweep(s, rail, .0084f, z < 0 ? firegold : ink, 36, 5);
        }
        sweep(
            s, [f](float u) { return line(u, f); }, .0281f, {Cooling, {.041f, .179f, .121f}, .225f, 0, f},
            42, 9);
    }
}
inline void wet(const Stage& s, Mat& m, V p, V uv, V& e, V& N) {
    float t = s.t;
    if (m.a != 0) {
        float r2 = sq(uv.x) + sq(uv.z);
        float r = sqrtf(r2);
        float angle = atan2f(uv.z, uv.x);
        float phase = angle * 2 + r * 21.3f + t * 9.41f;
        float etch = noise(uv.x * 63, uv.z * 63);
        float shear = fb2(r * 37 + etch * .28f, sin(phase) * 3, 3);
        V tint = m.a < 0 ? ice : ember;
        float light = m.a < 0 ? .19f + .81f * sm(70, 70.68f, t) : sm(71.69f, 74.71f, t);
        float caustic = pow4(.5f + .5f * cos(phase + shear * .841f));
        m.albedo = V{.016f, .04f, .064f};
        e = tint * ((.21f + .147f * shear + 1.7f * caustic) * sm(.051f, .3f, r) * light);
        N = norm(N + V{.051f * shear, .051f * etch, 0});
        m.kind = Black;
    } else {
        float q = uv.x;
        V tint = mix(ice, apricot, sm(.39f, .67f, q + .043f * m.b));
        float active = sm(q - .027f, q + .018f, (t - 70.71f) * .348f + .067f * sin(21 * m.b));
        float spark = gl((fract(q * 1.23f + m.b * .25f - t * .84f) - .5f) * 11);
        e = tint * (active * (.31f + .53f * spark));
        m.albedo = V{.043f, .061f, .101f};
        m.rough = .12f;
        m.kind = Black;
    }
}
inline void photons(Plate& p, const Stage& s) {
    float t = s.t;
    float pick = t - 70;
    RNG rng{761};
    V center = p.project(s.cam, V{-3.22f, 0, .371f});
    for (int i = 0; i < 2751; i++) {
        float f = rng.f(), d = rng.f(), v = fract(f - pick * .83f);
        float a = f * tau * 5 + t * 4.33f;
        float b = v * .453f;
        V point = p.project(s.cam, V{-3.22f, 0, .368f} + cir(a + b * 9, b));
        if (b > .056) p.disk(point, .56f + .83f * d, spark * (.55f * v));
    }
    if (t < 70.51f) pin(p, center, 3.3f, hit(t, 70, .11f) * 4.7f, spark);
    for (int j = -12; j < 12; j++) {
        float n = (j + .5f) / 12;
        for (int i = 0; i < 171; i++) {
            float frac = rng.f(), y = rng.z(), z = std::max(.29f, 1 - y * y);
            float q = fract(frac + pick * (.35f + .16f * z + .032f * rng.f()));
            float active = sm(q - .027f, q + .018f, (t - 70.71f) * .348f + .067f * sin(21 * n));
            if (active <= 0 || q < .065f || q > .942f) continue;
            V pt = line(q, n) + V{0, .022f * y, .026f * z};
            V d = p.project(s.cam, pt);
            if (d.z < .04f || d.x < 0 || d.y < 0 || d.x >= p.w || d.y >= p.h ||
                d.z > p.z.at(d.x, d.y) + .02f)
                continue;
            V color = mix(mix(ice, one, rng.f() * .69f), mix(apricot, vanilla, rng.f()),
                          sm(.37f, .64f, q + .051f * n));
            float power = .18f + .82f * sq(rng.f());
            V dx = p.project(s.cam, pt + line(q - .003f, n) - line(q, n));
            float focus = gl((s.cam.focus - d.z) / (.2f * s.cam.focus));
            p.line(d, dx, color, power * active * (.11f + focus * .7f));
            p.disk(d, .6f + 1.3f * power, color * (.12f + 1.03f * power * focus) * active);
        }
    }
}
} // namespace coolant
