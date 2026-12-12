#pragma once
#include "bus.h"
#include "font.h"
// The memory glyphs are constellations, not plates of type. Preserve each
// point's horizontal and vertical mass quantile while an ion changes state.
namespace upset {
struct Stipple {
    vector<V> front[2], hero[2];
    Stipple() {
        for (int bit = 0; bit < 2; bit++) {
            auto& line = titles::text(16 + bit);
            auto& letter = line.letters.front();
            vector<V> all;
            for (int k : {0, 1}) {
                int ny = k ? 68 : 13;
                float dot = 1.f / ny;
                auto& dest = k ? hero[bit] : front[bit];
                for (int y = -ny / 2 - 2; y <= ny / 2 + 2; y++)
                    for (int x = -int(ny * .4); x <= int(ny * .4); x++) {
                        float u = x * dot, v = y * dot;
                        float f = letter.alpha(4 * (u * line.cap - letter.x),
                                               4 * ((-.5f - v) * line.cap - letter.y)) /
                                  255.f;
                        if (f > .07f) dest.emplace_back(u, v, f);
                    }
            }
        }
    }
};
inline const Stipple& chips() {
    static Stipple o;
    return o;
}
inline void stage(Stage& s) {
    s.param[30] = 1;
    s.bloom = .219f;
    s.halation = .071f;
    s.grain = .33f;
    s.dispersion = .12f;
}
// Direction changes largely in depth. A long lens arrests the pass at the
// selected address, so there is no cut when the affected bit is isolated.
inline void draw(Plate& p, const Stage& s) {
    float t = s.t;
    float run = ez(98.614f, 99.942f, t);
    float track = ez(99.37f, 101.913f, t);
    float hold = wave(100.21f, 101.66f, 103.39f, 103.94f, t);
    float flip = sm(102.09f, 102.314f, t);
    float repair = sm(103.252f, 103.463f, t);
    float bit = flip * (1 - repair);
    float uptake = ez(103.51f, 104.112f, t);
    float h = expf(mix(-.05f, 2.319f, run) - 1.438f * track - 3.41f * uptake);
    float shift = .91f * sin(pi * track);
    V at = {-.97f * shift, -.557f * shift, 0};
    V view = ry((-1.468f + .786f * run) * (1 - track)) * rx((.32f * run - .035f) * (1 - track)) * Z;
    Camera cam;
    cam.aim(at + view * (h * (1.81f + .88f * track)), at, h, .14f * run - .179f * track + .039f * uptake);
    float F = p.h * cam.focal;
    auto project = [&](V point) { return p.project(cam, point); };
    V target = project({});
    V origin = target;
    float begin = sm(98.59f, 99.07f, t);
    float end = 1;
    V axis1 = norm(V{-2.14f, .92f, .611f});
    // Incident track. An isochronous trail makes the motion in depth visible.
    float len = 102.19f - t, incoming = len * (1.353f + .052f * len * len);
    auto path = [&](float r) {
        V v = axis1 * r;
        return v + V{.27f * sin(r * .76f), .41f * sin(r * .97f), -.37f * sin(r * .81f)};
    };
    V particle = path(incoming);
    auto& matrix = chips();
    float spark0 = hit(t, 102.19f, .11f), spark1 = hit(t, 103.39f, .137f);
    float blast = sm(102.115f, 102.21f, t) * sm(102.842f, 102.209f, t);
    float vote = wave(102.42f, 102.944f, 103.289f, 103.71f, t);
    float gather = ez(103.064f, 103.426f, t);
    RNG rng{199991};
    for (int k = -5; k <= 1; k++) {
        for (int j = -7; j <= 7; j++) {
            for (int i = -11; i <= 11; i++) {
                int m = (j + 58) * 277 + (i + 67) * 377 + (k + 31) * 14578;
                float rr = randf(m);
                float a0 = randf(m + 33);
                float phi = randf(m + 528);
                float amp = rr * .35f + .42f;
                bool core = k == 0 && i == 0 && j == 0;
                bool mirror = k == 0 && abs(i) == 1 && j == 0;
                bool selected = core || mirror;
                V center{i * 1.218f, j * 1.49f, k * 2.52f};
                if (k == 1) {
                    if (abs(i) < 3 || abs(j) < 2) continue;
                    center.x += .91f;
                }
                if (t < 99.48f && i < 0) amp *= sm(98.94f, 99.48f, t);
                center.x += (.31f * k + .39f * sin((i + j) * .41f + 2 * t)) * shift;
                center.z += (.131f * sin(j + i * .39f + t * 2.33f) - .076f * phi) * shift;
                if (mirror) center *= 1 - gather;
                if (mirror) center.z -= .182f * sin(gather * pi);
                V c = project(center);
                if (c.z < .25f) continue;
                float size = F / c.z;
                if (c.x + size < 0 || c.x - size > p.w || c.y + size < 0 || c.y - size > p.h) continue;
                float sharp = g((c.z - cam.focus) * .63f);
                float pulse = gl((t - 102.19f - center.len() * .047f) * 23);
                float near = gl((center - particle).len() * .67f);
                float bright = amp * (.14f + .86f * sharp) * (.065f + .175f * a0 + .29f * pow5(phi));
                bright *= 2.8f - 2.71f * hold;
                bright += .796f * pulse + near * .72f;
                V color = mix(arc, spark, a0) * bright;
                if (k < 0) color *= .31f;
                if (k == 1) color *= .21f;
                if (mirror) color = mix(color, frost * (.039f + .579f * vote), hold);
                if (core)
                    color = mix(spark, apricot, bit) * (1.18f + .41f * hold + spark0 * 5 + spark1 * 3.f);
                color *= end * (core ? 1 : begin);
                if (!selected) color *= sm(103.613f, 103.237f, t) * (1 - .755f * hold);
                if (core && t < 98.973f) color *= sm(98.63f, 98.968f, t);
                if (color.top() < .00012f) continue;
                int state = selected ? 0 : int(phi > .49f);
                bool fine = selected;
                if (!fine && size < 15 * p.k) {
                    p.disk(c, 1.8f, color * 1.42f);
                    continue;
                }
                const auto& alphabet = fine ? matrix.hero : matrix.front;
                const auto& digit = alphabet[state];
                float scale = fine ? (1.f / 68) : (1.f / 13);
                float cell = size * scale;
                float radius = cell * (fine ? .665f : .541f) / p.k;
                float defocus = 1 + .189f * (1 - sharp) * radius;
                float intensity = 1.f;
                if (fine) intensity *= 1.027f;
                if (mirror && fine) intensity *= sm(103.42f, 103.273f, t);
                V light = color * intensity;
                if (!fine) light *= .514f;
                if ((mirror || core) && t < 103.91f) {
                    p.disk(c, size * .89f / p.k, light * (.007f * sm(103.91f, 103.8f, t)));
                    p.disk(c, size * .51f / p.k, light * (.013f * sm(103.91f, 103.8f, t)));
                }
                int n = digit.size(), id = 0;
                float swirl = 4 * bit * (1 - bit);
                for (auto a : digit) {
                    V delta{};
                    float z = .0f;
                    if (core) {
                        const auto& one = matrix.hero[1];
                        V b = one[size_t(id) * one.size() / n];
                        float jx = randf(id * 69 + 223);
                        float jz = randf(id * 101 + 192);
                        float ang = 17.37f * jx + 3.81f * t;
                        float scatter = .302f * swirl * sq(jz);
                        a = mix(a, b, bit);
                        a.x += cosf(ang) * scatter;
                        a.y += sinf(ang) * scatter;
                        z = scatter * (jx - .5f) * 1.73f;
                        delta = V{0, 0, (jx - .5f) * .087f} * (1 - track);
                        if (run < 1) {
                            a.x *= run;
                            delta.z += (fract(id * .618f) - .5f) * .185f * (1 - run);
                        }
                    }
                    id++;
                    V q = center + delta + V{a.x, a.y, z};
                    V screen = project(q);
                    float jitter = randf(189 + id * 77 + m);
                    float energy =
                        .51f + .68f * jitter + .34f * gl((a.y + .5f - 1.2f * fract(phi + .63f * t)) * 7);
                    V tint = mix(light, frost * light, .43f * jitter);
                    if (core && t > 103.79f && abs(a.x) + abs(a.y) > .002f)
                        tint *= sm(104.004f, 103.809f, t);
                    if (core && t > 103.79f && abs(a.x) + abs(a.y) < .002f) {
                        tint = mix(tint, spark * 2, sm(103.81f, 104.0f, t));
                    }
                    if (core && flip < .9f) tint = mix(tint, one * (tint.lum() * 1.45f), .21f);
                    p.disk(screen, min(31.f, radius * defocus), tint * (energy * a.z / (defocus * defocus)),
                           .44f);
                }
                if (k == 0 && !core && size > 26 * p.k && t < 101.65f) {
                    V a = project(center + V{-.445f, -.65f, -.07f}),
                      b = project(center + V{-.445f, .653f, -.07f});
                    p.line(a, b, color, .14f * sharp);
                }
            }
        }
    }
    if (t < 98.94f) {
        float gate = sm(98.944f, 98.614f, t);
        float a = p.h * .127f * gate;
        for (int y = 0; y < p.h; y++) {
            for (int i = max(0, int(target.x - a - 1)); i < min(p.w, int(target.x + a + 1)); i++) {
                float rx = abs(i + .5f - target.x);
                p.at(i, y) += spark * (sat(a - rx) * gate * .986f);
            }
        }
    }
    // A very dilute field of electron-hole pairs follows the incident ray.
    float active = wave(99.07f, 99.804f, 102.3f, 102.915f, t);
    if (active > 0) {
        V leader = project(particle);
        V prev = leader;
        for (int i = 1; i < 628; i++) {
            float f = float(i) / 627;
            float r = incoming + f * (1.4f + .61f * sin(t * 1.2f));
            V pos = path(r);
            V q = project(pos);
            float a = active * sq(1 - f);
            p.line(q, prev, mix(vanilla, ember, f), a * (1.1f + 1.7f * sq(1 - f)));
            if (i % 2) {
                V d = project(pos + rng.vec() * (.009f + .123f * f * f));
                p.disk(d, (.96f + 1.83f * rng.f()), vanilla * (a * (1.71f + .53f * rng.f())));
            }
            prev = q;
        }
        pin(p, leader, 3.02f, active * 3.29f, vanilla, .226f);
        p.disk(leader, 46.5f, apricot * (.076f * active));
    }
    // Secondary tracks. As the copies vote, the impulse reverses colour.
    if (blast > .002f || vote > 0 || spark1 > .002f) {
        RNG scatter{418177};
        for (int j = 0; j < 491; j++) {
            V dir = scatter.dir();
            float speed = .37f + 2.075f * scatter.f();
            float a = scatter.f();
            float u = lin(102.182f, 102.72f + .394f * a, t);
            float r = (.08f + .85f * easeOut(0, 1, u)) * speed;
            float energy = blast * sq(1 - u) * (.13f + 1.73f * pow5(a));
            V q = project(dir * r);
            V c = mix(apricot, vanilla, a);
            if (energy > 0) {
                p.line(q, project(dir * (r - .08f * (1 - u))), c, energy);
                p.disk(q, .91f + 1.22f * a, c * energy);
            }
        }
        pin(p, origin, 6.1f, spark0 * 11.47f, vanilla, .103f);
        pin(p, origin, 4.22f, spark1 * 4.89f, spark, .43f);
        for (int i : {1, -1}) {
            V last{};
            for (int j = 0; j < 142; j++) {
                float u = j / 141.f;
                V pt{(1 - u) * i * 1.218f, .47f * sin(pi * u) * i, -.169f * sin(pi * u)};
                V v = project(pt);
                float f = gl((u - sm(102.738f, 103.387f, t)) * 11);
                if (j > 0) p.line(last, v, spark, vote * (.054f + f * 1.47f));
                last = v;
            }
        }
    }
    if (t > 103.81f) pin(p, origin, 8.9f, 1.31f * sm(103.81f, 104.f, t), spark, .18f);
}
} // namespace upset
