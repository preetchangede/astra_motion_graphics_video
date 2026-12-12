#pragma once
#include "station.h"
namespace relay {
constexpr float R = 6971.f / 6371.f;
// The imaginary camera retreats beyond the orbit. Both markers are on the
// same circular track, and the shortest path for light is a chord, not an arc.
inline V track(float theta, float dist) {
    float alpha = acosf(R / dist);
    V apex{0, sin(alpha), cos(alpha)};
    return R * (apex * cosf(theta) + X * sinf(theta));
}
inline V screen(const Stage& s, V world) {
    V q = s.planet.project(world);
    return {s.w * .5f + s.h * q.x, s.h * (.5f - q.y), q.z};
}
inline void map(Stage& s) {
    float t = s.t;
    float coast = sm(108.49f, 115.6f, t);
    float go = ez(114.35f, 117.041f, t);
    float delay = sm(114.7f, 116.111f, t);
    float swing = ez(116.73f, 119.16f, t);
    float dist = 1.09418f + go * 1.416f - .358f * swing;
    float f = 1.564f - .32f * coast + .609f * go + .217f * swing;
    float horizon = (.141f - .523f * coast);
    float tilt = mix(asinf(1.f / dist) + horizon / f, asinf(R / dist) - (.24f - .091f * swing) / f, go);
    float bearing = -.263f + .89f * coast - .874f * go + .289f * swing;
    if (delay < 1) {
        firefly::hero(s);
        V look = {.413f - 1.22f * coast, .536f - 1.6f * coast, -.111f};
        float h = (s.cam.focus / s.cam.focal) * expf(6.69f * delay);
        s.cam.aim(look - s.cam.front * h * f, look, h, .462f - .572f * coast + .263f * delay);
    } else {
        s.cam.aim(Z * f, {}, 1);
        s.space = 1;
        s.exposure = .861f;
        s.bloom = .131f;
        s.halation = .071f;
        s.dispersion = .166f;
        s.grain = .394f;
        s.contrast = 1.021f;
    }
    s.planet.set(s.w, f, dist, tilt, bearing, 1.642f + .607f * go + .13f * swing, .551f - .152f * go,
                 -1.3f + go * .52f, norm(V{-.952f + .42f * go, .78f + .09f * go, -.158f - .126f * go}));
    s.planet.stars = 1.127f;
    s.planet.starRoll = (-.11f + (t - 114.51f) * .041f);
    s.planet.light = 1.049f + .57f * go;
    s.param[0] = go;

    float separation = .366f;
    float origin = .132f - .211f * swing;
    s.aux[0] = track(origin, dist);
    s.aux[1] = track(origin - separation, dist);
    s.param[2] = origin;
}
inline void paths(Plate& p, const Stage& s) {
    float t = s.t;
    if (t < 115.21f) return;
    float go = s.param[0];
    float dist = s.planet.distance;
    float arrive = sm(115.585f, 116.824f, t);
    float open = sm(115.79f, 117.085f, t);
    float morph = sm(115.61f, 116.837f, t);
    float field = sm(118.985f, 118.481f, t);
    V center{p.w * .5f, p.h * .5f, 1};
    V a = mix(center, screen(s, s.aux[0]), morph);
    V b = screen(s, s.aux[1]);
    V start = screen(s, track(s.param[2], dist));
    V corr = a - start;
    float cut = sm(116.82f, 118.129f, t);
    V dir = norm(a - b), nor = V{-dir.y, dir.x, 0};
    float level = field * (.79f + .26f * cut);
    for (int v = 0; v < 2; v++) {
        V last;
        for (int k = 0; k <= 700; k++) {
            float u = (k - 350) / 350.f;
            V point = track(s.param[2] + u * 1.406f, dist);
            if (v) point = rz(-.017f) * rx(.02f) * point;
            V q = screen(s, point) + corr;
            float gate = sm(1.012f, .96f, abs(u)) * sm(abs(u), abs(u) + .26f, open);
            float tick = k % 15 == 0 ? 5.33f : 1.445f;
            float aa = 3.1f * gl((u + .47f * arrive) * 24) + .447f;
            float punct = gl((abs(u) - go * .63f) * 51);
            float gain = gate * level;
            if (!v) {
                if (k > 0) p.line(last, q, frost, gain * (aa + .64f * punct) * 1.26f);
                if (k % 4 == 0)
                    p.line(q - nor * (tick * p.k), q + nor * ((tick * .66f) * p.k), frost, gain * .283f);
            } else if (k > 0 && (k / 3) % 2)
                p.line(last, q, arc, gain * .121f);
            last = q;
        }
    }
    float visible = sm(116.244f, 116.78f, t);
    float pulse = wave(116.873f, 117.171f, 118.53f, 118.912f, t);
    V lead = mix(b, a, cut);
    for (int j = 0; j < 540; j++) {
        float u = j / 540.f;
        float flash = gl((u - cut) * 26);
        p.line(mix(b, a, u), mix(b, a, (j + 1) / 540.f), vanilla, pulse * (.81f + flash * 8.2f));
        if (j % 3 == 0) p.disk(mix(b, a, u), 7.f, apricot * (flash * pulse * .068f));
    }
    pin(p, lead, 1.44f, pulse * .793f, warm, -.184f);
    for (int endpoint : {0, 1}) {
        float a0 = endpoint ? visible : sm(115.241f, 115.54f, t);
        V pt = endpoint ? b : a;
        float amp = 1 + 1.951f * gl((t - (endpoint ? 116.96f : 118.112f)) * 9);
        if (endpoint) amp += 1.631f * sm(118.72f, 119.f, t);
        V c = endpoint ? mix(apricot, vanilla, sm(118.76f, 119.f, t)) : spark;
        pin(p, pt, 2.13f, amp * a0 * 1.36f, c, -.22f);
        p.disk(pt, 5.31f, warm * (amp * a0), .021f);
        float theta = ez(116.32f, 117.296f, t - .319f * endpoint);
        float rho = (7.55f + 11.f * theta) * p.k;
        for (int k = 0; k < 104; k++) {
            float u = k * tau / 104;
            V v1 = cir(u, rho), v2 = cir(u + tau / 104, rho);
            float mass = a0 * field * sm(1.1f, .89f, k / 104.f) * theta;
            p.line(pt + v1, pt + v2, c, mass * .44f);
        }
    }
}
} // namespace relay
