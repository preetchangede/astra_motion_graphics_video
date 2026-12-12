#pragma once
#include "hardware.h"
#include "panels.h"
#include "space.h"
namespace furnace {
struct Floor {
    vector<uint8_t> heat;
    Floor() {
        heat.resize(96 * 512 * 512);
        auto f = fopen("build/thermal.bin", "rb");
        if (!f || fread(heat.data(), 1, heat.size(), f) != heat.size()) abort();
        fclose(f);
    }
    float get(float u, float v, float time) const {
        float x = clamp(u * 511, 0.f, 510.999f), y = clamp(v * 511, 0.f, 510.999f);
        float t = clamp(time * 95, 0.f, 94.999f);
        int i = x, j = y, l = t;
        auto row = [&](int h) {
            auto p = heat.data() + i + j * 512 + h * 262144;
            return mix(mix(float(p[0]), float(p[1]), x - i), mix(float(p[512]), float(p[513]), x - i),
                       y - j);
        };
        return mix(row(l), row(l + 1), t - l) / 255;
    }
};
inline V palette(float h) {
    V c = mix(V{.019f, .014f, .092f}, V{.409f, .016f, .091f}, sm(0, .42f, h));
    c = mix(c, V{1.74f, .135f, .014f}, sm(.34f, .7f, h));
    return mix(c, V{3.811f, 1.68f, .241f}, sm(.657f, 1.02f, h));
}
inline void thermal(const Stage& s, Mat& m, V p, V uv, V& e, V& n) {
    float t = s.t;
    if (m.kind == Lane) {
        float v = abs(uv.y);
        float phase = m.b;
        float emit = wave(51.64f, 52.08f, 53.01f, 54.63f, t) * (1 - sm(0, .18f, abs(phase)));
        float step = p.x - p.y * .43f + 1.6f + .41f * phase;
        float h = gl((t - 53.64f - step * .48f) * 5.8f);
        float f = .37f + 2.07f * sm(53.74f, 56.89f, t);
        float o = .7f + .3f * sin(57 * step + 21 * t);
        float flash = hit(t, 55.37f + .052f * abs(step), .501f);
        float ramp = gl((step + 1.06f - (t - 52.9f) * 4) * 3.7f);
        e = vanilla * (.16f * o * flash + h * 1.43f + ramp * 1.29f) +
            V{1, .286f, .037f} * (emit * (.61f + 10 * gl(v * 2400)) + .028f + .168f * flash);
        e += ember * (sm(54.4f, 56.9f, t) * f / (2 + sq(step * 1.7f)));
        m.kind = Metal;
        return;
    }
    if (m.kind == Board) {
        V h = uv * 16;
        float b = abs(h.y - round(h.y));
        float etched = seam(h.y * 7 + .14f * floor(h.x), .162f, .16f) * sm(.48f, .22f, b);
        float pad = gl((b - .42f) * 51);
        float v = randf(int(h.x * 6 + 4400) + int(h.y + 400) * 165413);
        m.albedo = V{.009f, .013f, .025f} + V{.018f, .032f, .035f} * (etched * (.7f + .6f * v));
        e = V{.051f, .227f, .39f} * (.038f * pad * pow4(v));
        m.kind = Carbon;
        return;
    }
    static const Floor map;
    float x = p.x * .5f + .5f, y = p.y * .5f + .5f;
    float a = x * 8, b = y * 10;
    float u = fract(a), v = fract(b);
    float k = randf(3961 * (int)a + (int)b);
    float op = sat((t - 54.1f) / 4.8f);
    float thermal = map.get(x, y, op);
    float active = sm(53.61f, 55.17f, t);
    float left = sm(.427f, .38f, abs(u - .5f)) * sm(.44f, .419f, abs(v - .5f));
    float dx = seam(a * 6, .07f, .09f), dy = seam(b * 3, .033f, .07f);
    float contact = seam(b * 31, .039f, .15f) * seam(a * 4, .057f, .074f);
    float q = randf(int(a * 13) + 437432 * int(b * 11));
    float run = gl(((x + .16f * sq(y) - .54f) - (t - 54.646f) * .892f) * 13);
    float f = sin(a * 5 + b * 3 + k);
    float silicon = left * (.51f * k + .28f * q) + .173f * f;
    m.kind = Metal;
    m.albedo = mix(V{.054f, .072f, .139f}, V{.32f, .156f, .076f}, sat(silicon + .3f * dy + .26f * dx));
    m.albedo += V{.36f, .254f, .095f} * (.136f * contact + .264f * seam(a, .026f, .067f));
    m.rough = .137f + .127f * q + .04f * contact;
    float lines = max(seam(a, .028f, .071f), seam(b, .026f, .09f));
    float rib = (.31f + .09f * dx + .061f * dy + .25f * q + .14f * contact + .31f * left);
    V color = palette(thermal);
    float lattice = wave(55.16f, 55.7f, 57.77f, 58.84f, t);
    float iso = seam(thermal * 15, .086f, .121f);
    e = color * active * (rib + iso * .29f * lattice) +
        warm * (.047f * (contact + lines) * active + (.49f * lines + .31f * q) * run);
    e += V{1, .69f, .092f} * (sq(thermal) * lines * .48f);
    n = norm(n + V{q - .5f, k - .5f, .04f} * .007f);
}
inline void trace(Stage& s) {
    float t = s.t;
    float open = ez(52.f, 55.91f, t);
    float u = lin(52.f, 60.f, t);
    float rise = ez(54.29f, 58.1f, t);
    float close = ez(58.51f, 60.49f, t);
    float x = mix(-3.83f, -.46f, open) + .46f * rise;
    float h = expf(mix(-1.912f, .874f, open) + .68f * rise - .21f * close);
    float tilt = .933f * sm(52.38f, 54.81f, t) - .933f * rise;
    float yaw = -.50f * sm(52.71f, 55, t) + .50f * rise;
    float roll = .18f * open - .966f * rise - .44f * close;
    V aim{x, -.198f * sin(pi * u) * sm(52.78f, 54.1f, t), .014f + .14f * open};
    V eye = aim + rx(-tilt) * ry(yaw) * Z * h * (2.21f - .47f * open);
    s.cam.aim(eye, aim, h, roll);
    s.cam.aperture = 16.f * wave(52.11f, 53.4f, 55.45f, 57.15f, t) + 2;
    s.light.ambient = V{.003f, .006f, .009f};
    s.light.rotate = -.98f - .724f * u;
    s.light.blade = 2.12f - 3.73f * u;
    s.light.intensity = .73f;
    s.light.rim = V{1.f, .34f, .06f};
    s.light.bounce = .18f;
    s.light.fill = V{.13f, .46f, .72f};
    s.bloom = .121f;
    s.grain = .671f;
    s.ao = 1.14f;
    s.exposure = .71f + .37f * sm(55, 58.66f, t);
    s.halation = .116f;
    s.box({0, 0, -.092f}, {75, 75, .173f}, Mat{Board});
    RNG rng{717};
    for (int k = 0; k < 4; k++) {
        s.push({}, rz(k * pi * .5f));
        for (int j = -38; j <= 38; j++) {
            float b = j * .047f, bb = j * .084f;
            float m = 2.57f + .25f * abs(bb) + .291f * rng.f();
            float span = .018f + .006f * pow4(rng.f());
            Mat wire{Lane, {.52f, .24f, .098f}, .259f, float(k), float(j)};
            s.box({-(m + 6.46f) * .5f, bb, .011f}, {6.46f - m, span, .017f}, wire, .001f);
            V a{-m, bb, .011f}, v{-2.18f, b, .011f};
            s.link(a, v, span * .48f, wire);
            s.box({-1.95f, b, .011f}, {.46f, span, .019f}, wire);
            for (int i = 0; i < 3; i++) {
                if (rng.f() > .58f) continue;
                float f = m + .11f + .68f * i + rng.range(0, .54f);
                V via{-f, bb, .02f};
                s.push(via, rx(pi * .5f));
                s.cyl({}, .0231f, .006f, firegold, 10);
                s.cyl(Y * .004f, .014f, .006f, pitch, 10);
                s.pop();
            }
        }
        for (int j = -13; j <= 13; j++) {
            V node{1.74f, j * .119f, .077f};
            s.box(node, {.198f, .087f, .124f}, graphite, .009f);
            for (float sign : {-1.f, 1.f})
                s.box(node + X * (sign * .079f), {.041f, .089f, .145f}, silver, .005f);
            s.box(node + X * .198f, {.11f, .092f, .087f}, j % 3 ? blueiron : brass, .006f);
        }
        s.box({1.574f, 0, .141f}, {.066f, 3.13f, .124f}, graphite, .014f);
        s.box({1.491f, 0, .089f}, {.027f, 3.08f, .091f}, copper, .007f);
        for (int i = -9; i <= 9; i++) {
            V pos{1.276f, i * .147f, .103f};
            s.box(pos, {.327f, .124f, .064f}, slate, .006f);
            s.rect(pos + Z * .0321f, X * .156f, Y * .059f, Mat{Board});
            for (int j = 0; j < 11; j++)
                s.box(pos + V{-.128f + j * .026f, .035f, .035f}, {.006f, .052f, .009f}, electrum);
        }
        s.pop();
    }
    s.box({0, 0, .027f}, {3.048f, 3.048f, .055f}, graphite, .006f);
    s.box({0, 0, .061f}, {2.19f, 2.19f, .061f}, electrum, .031f);
    s.box({0, 0, .080f}, {2.111f, 2.111f, .089f}, blueiron, .024f);
    s.box({0, 0, .119f}, {2.022f, 2.022f, .057f}, brass, .01f);
    s.rect(Z * .148f, X * 1.003f, Y * 1.003f, Mat{Screen});
}
inline void display(Plate& p, const Stage& s) {
    float t = s.t;
    if (t < 52.85f) {
        float a = sm(52.85f, 52, t);
#pragma omp parallel for
        for (int j = 0; j < p.h; j++)
            for (int i = 0; i < p.w; i++) {
                float y = (j + .5f - p.h * .5f) / p.h;
                V c = V{1, .335f, .064f} * (.46f * gl(y * 25)) + vanilla * (5 * gl(y * 510));
                p.at(i, j) = mix(p.at(i, j), c, a);
            }
    }
    if (t > 55.2f) {
        RNG rnd{1105};
        float k = wave(55.2f, 57.36f, 58.94f, 59.99f, t);
        for (int j = 0; j < 5400; j++) {
            float x = rnd.z(), y = rnd.z();
            float h = fract(t * rnd.range(.26f, 1.53f) + rnd.f());
            float r = .16f + .72f * h;
            V loc{x + .032f * sin(19 * h + j), y + .022f * cos(t * 6 + x * 11), r};
            V point = p.project(s.cam, loc);
            if (point.z < .42f) continue;
            p.disk(point, .67f + rnd.f() * 1.37f, apricot * (k * .42f * sq(1 - h)));
            if (j % 4 == 0) p.line(p.project(s.cam, loc - Z * .029f), point, ember, k * .21f * sq(1 - h));
        }
    }
}
} // namespace furnace
