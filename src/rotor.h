#pragma once
#include "space.h"
#include "hardware.h"
#include "eclipse.h"
namespace rotor {
constexpr int blades = 13;
inline float turn(float t) {
    auto ramp = [](float x, float d) { return x < 0 ? 0 : x < d ? x * x / (2 * d) : x - .5f * d; };
    return -.217f - .37f * (t - 60) - 3.72f * ramp(t - 60.19f, 4.02f) + 3.69f * ramp(t - 65.19f, 3.8f);
}
inline V part(float u, float v, float j) {
    float phi = tau * j / blades + (.266f + .072f * sin(pi * u) - .097f * u) * v - .52f * u * u +
                .199f * sin(pi * u);
    return cir(phi, .213f + .752f * u - .052f * pow5(u) * v * v) +
           Z * (.105f * (.5f - v) * (.63f + u * .45f) + .024f * sin(pi * u));
}
inline void build(Stage& s) {
    float t = s.t, amin = turn(t);
    float broad = ez(60.42f, 64.19f, t), thin = ez(64.67f, 68.58f, t);
    float level = ez(63.09f, 64.93f, t);
    float pitch = 1.344f * (broad - thin) + .319f * ez(68.67f, 70.59f, t);
    float h = 2.42f + .4f * broad - .55f * thin - 1.68f * ez(68.39f, 70.22f, t);
    float yaw = .28f * sin((t - 60) * .91f) - .86f * sm(68.41f, 70.19f, t);
    V eye = rz(yaw) * rx(-pitch) * Z * (h * (2.47f - .83f * broad + .82f * thin));
    V bearing = Z * (.146f * ez(69.098f, 69.981f, t));
    s.cam.aim(eye + bearing, bearing, h, -.462f * broad - .74f * thin + .81f * sm(68.42f, 70, t),
              {0, .89f, -.39f});
    s.cam.aperture = 2.4f + 6 * sm(63, 64, t) + 5 * sm(68.24f, 70, t);
    s.ao = .78f;
    s.light.intensity = .82f;
    s.light.key = V{.95f, .97f, 1};
    s.light.rim = mix(V{1.54f, .457f, .14f}, V{.72f, .81f, 1.07f}, level);
    s.light.fill = V{.36f, .62f, 1};
    s.light.rotate = -.62f + .17f * (t - 60.f);
    s.light.blade = 1.13f - .18f * (t - 60);
    s.light.travel = 2.11f * sin(1.24f * t);
    s.light.bounce = .286f;
    s.light.shadow = .74f;
    s.light.ambient = V{.002f, .003f, .006f};
    s.vignette = .427f;
    s.bloom = .14f;
    s.halation = .077f;
    s.exposure = .79f + .19f * sm(64.81f, 65.66f, t);
    s.grain = .58f;
    s.contrast = 1.027f;
    s.push({}, rz(amin));
    for (int k = 0; k < blades; k++) {
        int n = 33, m = 9;
        for (int b : {-1, 1}) {
            for (int i = 0; i <= n; i++) {
                float u = float(i) / n;
                for (int j = 0; j <= m; j++) {
                    float v = float(j) / m;
                    V pt = part(u, v, k), a = part(u + .001f, v, k) - part(u - .001f, v, k),
                      z = part(u, v + .002f, k) - part(u, v - .002f, k);
                    V norm0 = norm(cross(a, z)) * float(b);
                    V N = norm0;
                    if (i == n) N = norm(N + norm(a) * .287f);
                    if (!j || j == m) N = norm(N + norm(z) * (j == 0 ? -.24f : .24f));
                    U t = s.vert(pt + norm0 * .0051f, N, {u, v, k * .01f});
                    if (i && j)
                        s.quad(t, t - 1, t - m - 2, t - m - 1,
                               {Iris, {.537f, .592f, .68f}, .232f, float(k)});
                }
            }
        }
        for (float v : {0.f, 1.f}) {
            for (int i = 0; i < n; i++) {
                float u = i / float(n);
                V a = part(u, v, k), b = part((i + 1.f) / n, v, k);
                s.quad(a + Z * .008f, b + Z * .008f, b - Z * .008f, a - Z * .008f, v ? chrome : electrum);
            }
        }
        for (int i = 0; i < m; i++) {
            V a = part(1, i / float(m), k), b = part(1, (i + 1.f) / m, k);
            s.quad(a + Z * .009f, b + Z * .009f, b - Z * .009f, a - Z * .009f, steel);
        }
    }
    s.push({}, rx(pi * .5f));
    s.cyl({}, .24f, .181f, ink, 92, .014f);
    s.cyl(Y * .096f, .219f, .034f, silver, 92, .006f);
    s.cyl(Y * .111f, .208f, .012f, graphite, 92, .001f);
    s.cyl(Y * .118f, .19f, .008f, chrome, 92, .003f);
    s.cyl(Y * .122f, .183f, .015f, {Aperture, {.16f, .182f, .219f}, .31f}, 96, .003f);
    s.cyl(Y * .132f, .053f, .009f, ink, 48, .003f);
    s.cyl(Y * .138f, .036f, .014f, brass, 6, .001f);
    s.cyl(Y * .146f, .021f, .003f, ::pitch, 6);
    for (int j = 0; j < 6; j++)
        nut(s, Y * .13f + xz(tau * (j + .5f) / 6, .148f), .012f, steel);
    s.cyl(-Y * .1f, .202f, .054f, graphite, 64, .004f);
    s.cyl(-Y * .179f, .093f, .118f, nickel, 32, .006f);
    s.cyl(-Y * .236f, .111f, .042f, ink, 48, .005f);
    s.pop();
    s.pop();
    s.push({}, rx(pi * .5f));
    Mat hot = glow(mix(apricot, spark, level) * (.26f + gl((t - 64.64f) * 4)));
    for (int j = 0; j < 3; j++) {
        float r = .981f + j * .023f;
        s.band({}, r, -.072f, r, .074f, graphite, 172);
        s.band({}, r, .074f, r + .023f, .074f, j == 1 ? ink : steel, 172);
        s.band({}, r + .023f, -.072f, r + .023f, .074f, ink, 172);
        s.band({}, r, -.072f, r + .023f, -.072f, steel, 172);
    }
    s.band({}, .972f, -.066f, .972f, .067f, graphite, 160);
    s.band({}, .972f, .067f, .981f, .074f, hot, 160);
    for (int j = 0; j < 120; j++) {
        V p = xz(tau * j / 120, 1.012f) + Y * .075f;
        if (j % 10 == 0)
            nut(s, p, .015f, brass, 10);
        else
            s.band({}, 1.004f, .075f, 1.017f, .075f, j % 2 ? nickel : graphite, 1, tau * j / 120,
                   tau * j / 120 + .004f);
    }
    for (int k = 0; k < 5; k++) {
        float a = tau * k / 5;
        s.link(-Y * .213f, -Y * .092f + xz(a, .997f), .019f, graphite);
    }
    s.pop();
    s.param[10] = sm(59.57f, 60.43f, t);
}
inline V project(Plate& p, const Stage& s, V obj) {
    if (s.t < 60) {
        float f = 2.47f;
        return V{p.w * .5f, p.h * .5f, 0} + V{obj.x, -obj.y, 0} * (p.h * f / (2.42f * f - obj.z)) + Z;
    }
    return p.project(s.cam, obj);
}
inline void whirl(Plate& p, const Stage& s) {
    float t = s.t;
    if (t >= 69.411f) {
        // A thin film of blue passes over the bearing before it becomes
        // the inlet of the cold plate. Hold the centres to the same axis.
        float q = sm(69.411f, 70.f, t);
        V pos = p.project(s.cam, Z * .146f);
        V light = V{.031f, .415f, .931f} * q;
        float close = ez(69.57f, 70.f, t);
        for (int j = 0; j < p.h; j++)
            for (int i = 0; i < p.w; i++) {
                float r2 = sq((i - pos.x) / p.h) + sq((j - pos.y) / p.h);
                p.at(i, j) *= 1 - .936f * close * sm(.06f, .212f, r2);
            }
        for (int b = 0; b < 3; b++)
            for (int lane = -7; lane <= 7; lane++) {
                float f = lane / 7.f;
                V prev;
                for (int j = 0; j <= 361; j++) {
                    float x = j / 361.f;
                    float a = 1.621f * (t - 69.91f) + tau * (b / 3.f + x * 1.37f) - 4.979f * q + .46f * f;
                    float r = mix(.163f, .012f, x) + .007f * f * sinf(9 * t + x * 7);
                    V pt = p.project(s.cam, Z * .146f + cir(a, r));
                    float gate = sm(x - .063f, x + .3f, q) * sm(.04f, .32f, x);
                    if (j && gate > 0)
                        p.line(prev, pt, light * (.086f + .171f * x) * gate * (1 - .91f * abs(f)), 1.41f);
                    prev = pt;
                }
            }
        p.disk(pos, 264.f, light * (.123f * close));
        p.disk(pos, 77.f, light * (.09f * q));
        p.disk(pos, 15.f, light * (.92f * q));
        p.filament(pos, 3.21f, V{.496f, .78f, 1.17f} * (3.674f * sm(69.819f, 70.011f, t)));
    }
    float k = ez(58.02f, 60.36f, t);
    float shape = wave(57.46f, 59.14f, 60.08f, 61.39f, t);
    float heat = sm(59.98f, 58.15f, t);
    if (t < 60.39f) {
        float m = t < 60 ? sm(60, 58.12f, t) : sm(60, 60.61f, t);
        for (V& c : p.pix)
            c *= m;
    }
    if (shape > 0) {
        Rot transform = rz(turn(t));
        RNG rnd{4844};
        float awaken = sm(57.42f, 59.93f, t);
        for (int lane = 0; lane < blades; lane++) {
            for (int j = 0; j < 62; j++) {
                float blade = lane, fracture = rnd.z();
                float v = (j + .5f) / 62;
                float a = rnd.f(), f = rnd.f();
                float q = fract(t * (.396f + .76f * a) + f);
                V prev;
                for (int i = 0; i <= 58; i++) {
                    float u = i / 58.f;
                    V b = part(u, v, blade);
                    V org = cir(tau * (blade + v) / blades, u * .79f + .026f);
                    float r = pow4(u) * sin(v * 16 + i * .22f + t * 4) * (.18f + .12f * f);
                    V pt = transform * mix(org + cir(v * 5 + u * 7 + t * 2, r * .71f), b, k);
                    pt.z += .06f * heat * fracture;
                    V point = project(p, s, pt);
                    float h = shape * (.17f + .83f * sm(awaken + .12f, awaken, u));
                    float weight =
                        (.037f + .073f * a + .271f * pow5(a)) * (.34f + 2.37f * gl((u - q) * 17));
                    if (i > 0) p.line(prev, point, mix(ember, vanilla, a), weight * h);
                    prev = point;
                }
            }
        }
        for (int i = 0; i < 9; i++) {
            V center = project(p, s, Z * .13f);
            engraved::arcLine(p, center, .079f + i * .0018f, turn(t), turn(t) + tau * k,
                              i == 5 ? vanilla : apricot, shape * (i == 5 ? 2 : .35f));
        }
    }
    if (t < 60.87f || t > 65.63f) return;
    float air = wave(60.87f, 62.94f, 64.97f, 65.31f, t);
    float age = t - 60;
    RNG rng{368};
    for (int i = 0; i < 12856; i++) {
        float radius = .207f + .754f * sqrtf(rng.f());
        float v = rng.f(), flow = .32f + rng.f() * .26f;
        float omega = rng.z();
        float ph = rng.f() * tau;
        float lum = pow4(rng.f());
        float w = fract(v + flow * age);
        float size = .53f + lum * 1.27f;
        float shut = sm(65.09f + .28f * radius, 64.96f + .28f * radius, t);
        auto read = [&](float f) {
            float z = 2.11f - 4.22f * f;
            float ph0 = ph - .38f * age - 1.49f * sm(.38f, -.95f, z) + .11f * sin(age * 6 + ph + z);
            float r = radius * (1 + .22f * sq(z) * .65f) + omega * .024f * sin(z * 7 + age * 4.7f);
            return p.project(s.cam, cir(ph0, r) + Z * z);
        };
        V pt = read(w);
        if (pt.z < .2f || pt.x < 0 || pt.y < 0 || pt.x >= p.w || pt.y >= p.h || pt.z > p.z.at(pt.x, pt.y))
            continue;
        V color = mix(arc, one, rng.f() * .92f) * ((.41f + lum) * air * shut * sq(sin(w * pi)));
        p.disk(pt, size, color * .65f);
        p.line(pt, read(w - .007f - .019f * lum), color, .43f);
    }
}
} // namespace rotor
