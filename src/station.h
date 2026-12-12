#pragma once
#include "wing.h"
#include "bus.h"
namespace firefly {
using bus::blanket;
using bus::offwhite;
using bus::woven;
// A folded mirror in a two-axis optical terminal. The rim, front coating and
// central light have separate clocks, so the same terminal can receive or send.
constexpr V port{0, -12.247f, 2.986f};
inline void lens(Mat& m, const Stage& s, V uv, V p, V n, V d, V& e, V& N) {
    float r = root(sq(uv.x) + sq(uv.z));
    float theta = atan2f(uv.x, uv.z);
    float mu = abs(dot(d, n));
    float a = sin(theta * 2.85f + .42f * cos(theta * 5.f) + r * 2.1f);
    float glint = gl((r - .631f) * 151) + .7f * gl((r - .442f) * 128);
    float bright = gl((r - .138f) * 22) * .253f + .64f * gl((r - .519f) * 41);
    float flake = 1.f + .215f * noise(uv.x * 915, uv.z * 915);
    float edge = sm(.77f, .16f, r);
    float rim = .37f + .41f * sin(663 * r) + .15f * cos(11.91f * r - .7f);
    V coating = mix(V{.132f, .022f, .227f}, V{.006f, .156f, .264f},
                    sat(.55f + .45f * sin(21 * r + 9.4f * mu + theta * 2)));
    m.albedo = coating * (.127f + .37f * bright);
    m.rough = .124f;
    m.kind = Die;
    e = coating * ((.012f + .065f * glint + .39f * bright + .117f * rim) * (.71f + .33f * a) * flake);
    e += spark * (glint * .41f * sq(a));
    e += V{.02f, .095f, .123f} * (edge * .051f + .009f * rim);
    e += V{.063f, .259f, .456f} * (.21f * gl((r - .208f) * 72));
    if (s.t < 105.62f) e += spark * (sm(105.62f, 104.085f, s.t) * gl(r * 14) * .141f);
    if (s.t > 118) e += apricot * (gl((s.t - 122.26f) * 4.3f) * 2.31f * gl(r * 5));
    N = norm(n + n * (a * .001f));
    (void)p;
}
inline void scope(Stage& s, bool detail, float beacon, float open = 1) {
    // Z out, local Y up. The gimbal and lens are always in local metres.
    s.push({}, rx(pi * .5f));
    int n = detail ? 152 : 32;
    s.cyl(-Y * .749f, 1.099f, .631f, blanket, 16, .046f);
    s.cyl(-Y * .522f, 1.13f, .179f, blueiron, n, .021f);
    s.cyl(-Y * .37f, 1.017f, .409f, nickel, n, .057f);
    s.cyl(-Y * .171f, .956f, .31f, graphite, n, .013f);
    s.cyl(-Y * .118f, .89f, .211f, chrome, n, .014f);
    s.cyl(-Y * .041f, .835f, .054f, pitch, n, .008f);
    s.cyl(-Y * .018f, .707f, .031f, steel, n, .003f);
    s.cyl(-Y * .003f, .697f, .016f, blueiron, n, .003f);
    s.band({}, .684f, .006f, .684f, .077f, ink, n);
    s.band({}, .683f, .077f, .725f, .077f, chrome, n);
    s.band({}, .725f, .077f, .725f, -.018f, graphite, n);
    if (detail) {
        for (int i = 0; i < 8; i++) {
            float y = .008f + i * .0081f;
            s.band({}, .684f, y, .671f, y + .004f, i % 2 ? nickel : ink, n);
        }
        for (int i = 0; i < 64; i++) {
            float angle = tau * (i + .5f) / 64;
            V r = xz(angle);
            s.cyl(r * .919f, .017f, .037f, steel, 10);
            if (i % 4 == 0) {
                nut(s, r * .826f - Y * .011f, .046f, nickel);
                s.push({}, ry(angle));
                s.box({0, -.268f, 1.02f}, {.136f, .307f, .109f}, ink, .019f);
                s.box({0, -.268f, 1.073f}, {.059f, .268f, .019f}, steel);
                s.box({0, -.02f, .753f}, {.066f, .041f, .045f}, electrum);
                s.pop();
            }
        }
        for (int i = 0; i < 19; i++) {
            float a = tau * i / 19 + .09f * open;
            float r = .749f - open * .128f;
            V v = xz(a);
            s.push(v * r + Y * .019f, ry(-a + .106f));
            s.box({0, 0, 0}, {.051f, .019f, .011f}, ink);
            s.pop();
        }
    }
    Mat lens{Glass, {.042f, .127f, .213f}, .115f};
    int l = detail ? 18 : 3;
    for (int i = 0; i < l; i++) {
        float r = i * .664f / l, q = (i + 1) * .664f / l;
        s.band({}, r, .063f - .125f * r * r, q, .063f - .125f * q * q, lens, n);
    }
    if (detail) {
        for (int k = 0; k < 13; k++) {
            float spin = k * tau / 13 + .75f * open;
            float r = .158f + open * .452f;
            V a = xz(spin, r), b = xz(spin + tau / 13, r);
            V c = xz(spin + 1.09f, .67f), d = xz(spin + 1.09f + tau / 13, .67f);
            V y = Y * .067f;
            s.quad(a + y, b + y, d + y, c + y, k % 3 ? pitch : ink);
            s.link(a + y + Y * .002f, c + y + Y * .002f, .003f, slate, 5);
            s.link(a + y, b + y, .0018f, steel, 5);
        }
    }
    s.cyl(Y * .069f, .151f, .025f, pitch, n);
    s.cyl(Y * .084f, .131f, .018f, steel, n);
    s.cyl(Y * .093f, .119f, .019f, ink, n);
    s.cyl(Y * .103f, .064f, .008f, glow(spark * (.023f + 1.63f * beacon)), n);
    if (detail) {
        s.band({}, .071f, .111f, .076f, .111f, nickel, n);
        for (int i = 0; i < 4; i++)
            s.link(xz((i + .5f) * pi * .5f, .139f) + Y * .073f, xz((i + .5f) * pi * .5f, .693f) + Y * .056f,
                   .008f, ink, 8);
        for (int i = 0; i < 12; i++) {
            float phi = (i + .5f) * tau / 12;
            s.push({}, ry(phi + .128f));
            s.box({0, -.01f, .793f}, {.124f, .021f, .057f}, ink, .004f);
            s.box({0, .003f, .79f}, {.071f, .008f, .016f}, i % 3 ? chrome : glow(vanilla * 1.24f));
            s.pop();
        }
    }
    s.pop();
}
inline void spine(Stage& s, int detail) {
    s.push({}, Rot{}, 1.078f);
    bus::barrel(s, 0);
    s.pop();
    for (int dir : {1, -1}) {
        s.push({}, dir > 0 ? Rot{} : rz(pi));
        // The load path wrapped around the power store.
        truss(s, Y * 4.4f, Y * 21.46f, X, 2.244f, 14, .113f, steel);
        s.cyl(Y * 15.093f, .931f, 21.98f, graphite, 24);
        for (int k = 0; k < 8; k++) {
            float y = 5.85f + k * 2.616f;
            s.push(Y * y, ry(k * .17f));
            s.cyl({}, 1.402f, 2.315f, k % 3 ? blanket : ink, 12, .061f);
            s.cyl(Y * .952f, 1.481f, .213f, nickel, 16);
            s.cyl(-Y * .963f, 1.489f, .197f, blueiron, 16);
            s.cyl(Y * .775f, 1.456f, .063f, copper, 16);
            for (int j = 0; j < 6; j++) {
                s.push({}, ry(tau * (j + .5f) / 6));
                s.box(Z * 1.402f, {.925f, 1.348f, .322f}, (k + j) % 3 ? ink : ceramic, .045f);
                s.box(Z * 1.585f, {.731f, .829f, .122f}, j % 2 ? wrap : woven);
                s.box({0, .509f, 1.58f}, {.791f, .071f, .115f}, electrum);
                if (detail)
                    for (int u = 0; u < 8; u++)
                        s.box({0, .313f - u * .098f, 1.655f}, {.613f, .043f, .107f},
                              u % 3 ? graphite : steel);
                s.pop();
            }
            s.pop();
        }
        for (int sign : {-1, 1}) {
            for (int side : {-1, 1}) {
                s.push({sign * 1.553f, 0, side * 1.11f});
                s.link(Y * 3.3f, Y * 25.2f, .111f, steel);
                s.link(Y * 3.5f + X * .176f, Y * 25.24f + X * .176f, .053f, copper);
                for (int j = 0; j < 7; j++) {
                    s.box(Y * (4.18f + j * 3.464f), {.412f, .222f, .336f}, slate, .02f);
                }
                s.pop();
            }
            s.box({sign * 1.41f, 8.3f, .11f}, {.737f, 6.56f, 1.73f}, wrap, .096f);
            s.box({sign * 1.51f, 17.27f, 0}, {.43f, 2.74f, 1.79f}, steel, .05f);
            s.box({sign * 1.52f, 17.27f, .901f}, {.57f, 2.286f, .441f}, ink, .049f);
            s.box({sign * 1.52f, 17.27f, 1.14f}, {.41f, 1.875f, .123f}, wrap);
        }
        for (int j : {1, -1}) {
            float x = j * 2.16f;
            s.link({x, 15.11f, 1.73f}, {x, 23.81f, 1.73f}, .081f, steel, 6);
            s.link({x, 15.11f, 1.73f}, {0, 12.451f, .52f}, .142f, nickel, 6);
            s.box({x, 15.11f, 1.73f}, {.651f, .71f, .85f}, wrap, .057f);
            s.link({x, 23.81f, 1.73f}, {0, 25.264f, .39f}, .13f, chrome, 8);
            s.box({1.115f * j, 23.4f, 1.049f}, {1.229f, 2.781f, 2.124f}, woven, .11f);
            s.box({1.115f * j, 23.4f, 2.16f}, {1.128f, 2.731f, .309f}, wrap, .052f);
            s.box({1.115f * j, 23.41f, 2.318f}, {1.196f, .388f, .402f}, ink);
            for (int k = 0; k < 5; k++) {
                s.box({x, 16.5f + k * 1.42f, 1.73f}, {.242f, .193f, .221f}, electrum);
            }
        }
        // Supported launch ring and docking face.
        s.cyl(Y * 26.22f, 1.476f, 1.187f, nickel, 24, .116f);
        s.cyl(Y * 26.84f, 1.298f, .414f, offwhite, 24, .051f);
        s.cyl(Y * 27.14f, 1.392f, .213f, ink, 24);
        s.cyl(Y * 27.29f, .989f, .191f, firegold, 24);
        s.cyl(Y * 27.41f, .821f, .162f, blueiron, 24);
        s.pop();
    }
    s.box({0, port.y, 1.54f}, {2.724f, 2.686f, 1.259f}, pitch, .129f);
    for (float j : {-1.f, 1.f}) {
        s.box({j * 1.233f, port.y, 2.166f}, {.381f, 2.713f, .773f}, nickel, .057f);
        s.box({j * 1.231f, port.y, 2.53f}, {.156f, 2.204f, .094f}, electrum, .015f);
        s.link({j, port.y, 2.308f}, {1.575f * j, port.y, 2.308f}, .213f, graphite, 24);
        if (detail)
            for (int k = -5; k <= 5; k++) {
                s.box({j * 1.186f, port.y + k * .214f, 2.516f}, {.253f, .056f, .162f}, graphite, .014f);
            }
    }
    s.push(port);
    scope(s, detail, sm(105.84f, 104.14f, s.t), ez(104.143f, 105.263f, s.t));
    s.pop();
}
inline void appendages(Stage& s, float fold, float bias) {
    // Rectangular wings track the Sun. The four smaller, double-sided
    // radiator banks present their thin edges to it.
    for (int d : {-1, 1}) {
        s.push({}, d > 0 ? Rot{} : rz(pi));
        for (int j : {-1, 1}) {
            float y = j * 7.94f;
            s.push({3.83f, y, 0});
            float a = .114f * bias + .163f * j * bias + .024f;
            wing::ribbon(s, j > 0 ? 13 : 2, fold, a, 0);
            s.box({-.221f, 0, 0}, {.426f, 14.651f, .381f}, blueiron);
            s.push({}, rx(a));
            for (float edge : {-1.f, 1.f}) {
                V v = Y * (7.12f * edge);
                for (int k = 0; k <= 10; k++) {
                    s.box(v + X * (4.86f * k) + Z * .051f, {.339f, .512f, .43f}, k % 2 ? silver : electrum);
                }
                s.link(v - Z * .14f, v + X * 48.58f - Z * .14f, .143f, ink, 8);
                s.link(v + Z * .152f + Y * (.09f * edge), v + X * 48.58f + Z * .152f + Y * (.09f * edge),
                       .043f, brass, 7);
            }
            for (float v : {-.54f, 0.f, .54f}) {
                s.box({48.74f, v * 12, -.139f}, {.46f, .891f, .66f}, wrap);
                s.box({48.92f, v * 12, -.139f}, {.263f, .33f, .883f}, ink);
            }
            s.pop();
            s.pop();
            s.push({0, y, .03f});
            truss(s, X * 1.43f, X * 2.41f, Y, 1.37f, 3, .102f, nickel);
            s.box(X * 1.769f, {1.27f, 2.238f, 2.199f}, graphite, .149f);
            s.box(X * 2.82f, {1.152f, 1.81f, 1.69f}, wrap, .119f);
            s.link(X * 1.39f, X * 4.3f, .496f, steel, 12);
            for (int i = 0; i < 5; i++) {
                s.box(X * (2.293f + i * .279f), {.153f, 1.956f, 1.787f}, i % 2 ? ink : nickel, .024f);
            }
            s.pop();
            s.push({0, 21.61f * j, -.42f});
            truss(s, {}, X * 3.2f, Y, 1.12f, 3, .121f);
            s.box(X * 1.65f, {1.11f, 2.39f, 2.601f}, ink, .174f);
            s.box(X * 2.272f, {.671f, 2.006f, 2.13f}, wrap, .066f);
            s.link(X * 1.997f, X * 4.1f, .536f, steel, 12);
            s.push(X * 3.25f, rx(j * (1.29f - .38f * bias)));
            radiant::bank(s, 0, fold);
            s.box(X * (-.17f), {.357f, 10.73f, .38f}, silver);
            for (float a : {1.f, -1.f}) {
                V v = Y * (5.282f * a);
                s.link(v, v + X * 24.86f, .172f, steel, 8);
                s.link(v - Y * (a * .232f) + Z * .155f, v + X * 24.86f - Y * (a * .232f) + Z * .155f, .061f,
                       firegold, 8);
                for (int i = 0; i < 7; i++)
                    s.box(v + X * (i * 4.13f), {.388f, .524f, .44f}, ink);
            }
            s.pop();
            s.pop();
        }
        s.pop();
    }
}
inline void hero(Stage& s) {
    float t = s.t;
    float g = lin(104.f, 114.5f, t);
    float lift = ez(103.92f, 108.75f, t);
    float scale = ez(105.54f, 110.437f, t);
    float coast = sm(108.49f, 115.6f, t);
    float yaw = -.041f + .746f * lift - .079f * scale - 1.52f * coast;
    float tilt = .019f - .852f * lift + .266f * scale + 1.433f * coast;
    float roll = .017f - .661f * lift + 1.106f * scale - .572f * coast;
    float height = expf(.762f + 1.52f * lift + 2.275f * scale + .093f * g - .013f * coast);
    float focal = 1.51f - .657f * lift + .711f * scale - .32f * coast;
    V aim = mix(port + Z * .064f, V{.413f, .536f, -.111f}, sm(105.92f, 109.68f, t));
    aim += V{-1.22f * scale * coast, -1.6f * scale * coast, 0};
    V eye = aim + ry(yaw) * rx(-tilt) * Z * (height * focal);
    s.cam.aim(eye, aim, height, roll);
    s.cam.aperture = 15.f * sm(107.4f, 104.f, t);
    s.aux[0] = port + Z * .107f;
    float dir = sm(105.09f, 111.77f, t);
    s.solar = norm(V{-.81f + .94f * dir, .634f - .817f * dir, 1.f});
    s.earthward = norm(V{.19f, -.91f, -.384f});
    s.space = .79f + .21f * lift;
    s.light.ambient = {.0f, .0f, .001f};
    s.light.rotate = .934f + g;
    s.light.blade = -.628f + 1.95f * g;
    s.light.travel = .79f - g;
    s.light.bounce = .22f * sm(106.963f, 104.762f, t);
    s.light.dark = .036f;
    s.light.shadow = .947f;
    s.light.intensity = .921f;
    s.param[31] = .063f;
    s.exposure = (1.02f - .24f * scale + .12f * coast);
    s.power = .487f + .49f * dir;
    s.bloom = .132f;
    s.halation = .071f;
    s.dispersion = .171f;
    s.grain = .394f;
    s.contrast = 1.021f;
    spine(s, 1);
    appendages(s, 0, .772f * sm(106.2f, 108.6f, t) - .62f * coast);
    float d = 1.09418f;
    float angle = asinf(1 / d) + (.51f - .73f * lift + .361f * scale - .523f * coast) / focal;
    float bearing = -.392f + .613f * lift - .484f * scale + .89f * coast;
    V key = norm(V{-.952f, .78f, -.158f});
    s.planet.set(s.w, focal, d, angle, bearing, 1.45f + .192f * g, .441f + .11f * g, -1.3f, key);
    s.planet.stars = 1.127f;
    s.planet.starRoll = roll * .77f;
    s.planet.light = .911f + .138f * g;
    for (int d : {1, -1})
        for (int j : {1, -1}) {
            s.push({d * 2.78f, 15.5f * j, .81f}, ry(.28f * d));
            s.cyl({}, .391f, 2.16f, nickel, 16);
            s.cyl(Y * (.84f * j), .517f, .929f, wrap, 12);
            s.box({0, 1.27f * j, 0}, {.99f, .3f, 1.14f}, ink);
            s.box({0, 1.483f * j, 0}, {.613f, .31f, .693f}, chrome);
            s.link(Y * (1.4f * j), Y * (4.159f * j), .035f, chrome);
            s.sphere(Y * (4.12f * j), V(.088f), glow(vanilla * .424f), 8, 4);
            s.pop();
        }
}
inline void caustic(Plate& p, V q, float strength, V hue, float inclination = 0) {
    if (q.z < .001f || strength < .001f) return;
    V center{p.w * .5f, p.h * .5f, q.z};
    V axis = center - q;
    float off = atan2f(axis.y, axis.x);
    pin(p, q, 4.6f, 10.4f * strength, hue, off + .226f);
    p.disk(q, 126.5f, hue * (strength * .096f));
    p.disk(q, 59, hue * (strength * .134f));
    p.disk(q, 462.f, hue * (strength * .029f));
    p.disk(q + axis * .476f, 83, V{.017f, .045f, .053f} * strength);
    p.disk(q + axis * 1.627f, 151, V{.018f, .037f, .051f} * strength);
    p.disk(q + axis * 1.93f, 62, V{.019f, .046f, .052f} * strength);
    for (int d : {1, -1}) {
        V step = cir(inclination, p.w * .861f * d / 128);
        for (int j = 0; j < 128; j++) {
            float u = j / 128.f;
            V a = q + step * j;
            p.line(a, a + step, V{.39f, .653f, 1}, strength * gl(u * 5.4f) * .729f);
            p.line(a + Y * 2 * p.k, a + step + Y * 2 * p.k, hue, strength * gl(u * 6.5f) * .183f);
            p.line(a - Y * 2 * p.k, a + step - Y * 2 * p.k, hue, strength * gl(u * 6.5f) * .238f);
        }
    }
    for (float j : {.68f, 1.57f, 1.73f}) {
        V loc = q + axis * j;
        float R = (j == .68f ? 180 : 112) * p.k;
        for (int k = 0; k < 312; k++) {
            float phi = k * tau / 312;
            float gain = sq(.5f + .5f * cos(phi - off)) * strength;
            p.line(loc + cir(phi, R), loc + cir(phi + tau / 312, R), spark, gain * .083f);
        }
    }
}
inline void gleam(Plate& p, const Stage& s) {
    float t = s.t;
    V at = p.project(s.cam, s.aux[0]);
    if (t < 104.61f) {
        for (auto& v : p.pix)
            v *= sq(sm(104.01f, 104.61f, t));
        p.disk(at, 31.f, spark * (1.51f * sm(104.54f, 104.f, t)));
    }
    if (t > 109.3f && t < 112.9f) {
        float u = t - 111.0417f;
        V q = p.project(s.cam, {42.71f, 14.99f, 1.16f});
        caustic(p, q, gl(u * 3.71f) * 1.535f, V{1, .812f, .552f}, -.0021f);
    }
    if (t > 105.9f && t < 107.41f) {
        V q = p.project(s.cam, port + V{-.511f, -.723f, .071f});
        caustic(p, q, gl((t - 106.5625f) * 8.43f) * .331f, warm);
    }
    pin(p, at, 8.93f, 1.31f * sm(105.28f, 104.04f, t), spark, .18f);
}
} // namespace firefly
