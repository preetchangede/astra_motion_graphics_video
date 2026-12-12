#pragma once
#include "space.h"
#include "hardware.h"
namespace helium {
inline void build(Stage& s) {
    float t = s.t;
    s.param[30] = 1;
    s.grain = .67f;
    s.halation = .18f;
    s.bloom = .168f;
    s.dispersion = .47f;
    s.contrast = 1.026f;
    s.exposure = 1.04f + .47f * sm(28, 32, t);
}
struct Sun {
    atlas::Tex<4096, 4> field;
    Sun() {
        auto f = fopen("build/sun.bin", "rb");
        if (!f) abort();
        field.load(f);
        fclose(f);
    }
};
inline void emulsion(Plate& p, const Stage& s) {
    static const Sun data;
    float t = s.t, age = t - 25;
    float away = ez(26.8f, 32.87f, t);
    float r = 1.36f * expf(-.087f * age - 1.38f * away);
    float angle = 1.178f + .155f * away + .022f * age;
    float x = mix(-.21f - .061f * age, -.05f, (away));
    float y = mix(-r - .117f + .014f * age, .069f, away);
    float scan = sm(30.83f, 32.22f, t);
    V center{(.5f * p.w + x * p.h), (.5f - y) * p.h, 1};
    float radius = p.h * r;
    float initial = 4 * pow4(sm(25.5f, 24.87f, t));
    Rot rot = ry(-1.78f + .026f * age) * rx(.76f) * rz(-angle + .24f);
    float motion = age * .92f;
    float radiusInv = 1 / radius;
    float bright = .42f + .53f * away;
    int lod = clamp(int(log2f(447.f / radius)), 0, 3);
#pragma omp parallel for schedule(static)
    for (int j = 0; j < p.h; j++)
        for (int i = 0; i < p.w; i++) {
            float a = (i + .5f - center.x) * radiusInv, b = (center.y - j - .5f) * radiusInv;
            float rho = sqrtf(a * a + b * b + .00000001f), dist = rho - 1;
            float z = root(1 - rho * rho);
            float ld = max(.0f, dist);
            float az = atan2f(b, a) - angle;
            float edge = gl(az * 3);
            float grain = noise(az * 913 + age * .91f, dist * 117 - age * 4);
            float haze = noise(az * 213 + age * .12f, dist * 27 - age * 1.53f);
            float falter = noise(az * 42 - .31f * age, dist * 9 - age * .74f);
            float thick = ld * (1.35f - .42f * falter - .12f * haze);
            float corona = (.098f + edge * .21f) * g(13 * thick) + .012f * g(3 * ld);
            V c;
            if (dist > 0) {
                float fil = max(.04f, .52f + .43f * grain + .25f * haze + .13f * falter);
                c = V{1, .138f, .011f} * (corona * (.76f + .38f * fil) + .038f * expf(-7 * thick));
                float v = 1 / (1 + 209 * ld / (.84f + .29f * fil + .14f * falter));
                c += V{1, .23f, .009f} * ((5.84f * sq(v) + .21f * v) * fil * fil);
                c += V{1, .6f, .076f} * (2.91f * gl(ld * 650) * fil);
            } else {
                V hit = rot * V{a, b, z};
                float tx = atlas::longitude(hit);
                float ty = atlas::latitude(hit);
                float pack[4], q[4];
                data.field.sample(tx + .0022f * motion, ty, lod, pack);
                float px = tx + .0029f * sin(motion + 6 * pack[3]) + .0035f * age;
                float py = ty + .0042f * cos(motion * .7f + 8 * pack[2]);
                data.field.sample(px, py, lod, q);
                if (abs(hit.y) > .64f) {
                    float blend = sm(.64f, .86f, abs(hit.y));
                    float p2[4], q2[4];
                    float u = .48f + hit.z * .183f, v = .51f + hit.x * .36f;
                    data.field.sample(u + .0022f * motion, v, lod, p2);
                    data.field.sample(u + .0035f * age + .0029f * sin(motion + 6 * p2[3]),
                                      v + .0042f * cos(motion * .7f + 8 * p2[2]), lod, q2);
                    for (int k = 0; k < 4; k++) {
                        pack[k] = mix(pack[k], p2[k], blend);
                        q[k] = mix(q[k], q2[k], blend);
                    }
                }
                float live = pack[0] * .36f + q[0] * .81f + pack[1] * .13f - .083f;
                float web = 1.23f + sq(1 - z) * 1.04f;
                float v = (.115f + live * live * 5.12f) * web * (.65f + .72f * pack[1]);
                c = V{1, .049f + .215f * live, .004f + .021f * sq(live)} * v;
                c += V{1, .465f, .048f} * (2.4f * sq(live) * sq(live));
                c += V{1, .271f, .032f} * ((.63f + .24f * grain + .27f * haze) * gl(dist * 172));
            }
            float energy = (.82f + .32f * edge + .13f * haze + .19f * grain) * expf(-ld * 67);
            c += V{1, .278f, .02f} * (energy * gl(215 * dist));
            p.at(i, j) = c * bright +
                         V{1, .813f, .533f} * (initial * g((a - .41f) * 2.15f) * g((b - 1.167f) * 2.15f)) +
                         V(.00027f);
        }
    // Loop bundles. Each filament rises along a different magnetic tube.
    RNG rng{771};
    for (int group = 0; group < 35; group++) {
        float phi = angle + (group == 0 ? 0 : group == 1 ? -.29f : group == 2 ? .36f : rng.z() * pi);
        bool hero = group == 0;
        float width = hero ? .181f : rng.range(.025f, .135f);
        float life = hero ? sm(24.64f, 28.9f, t) : (.78f + .22f * sin(age * .82f + phi * 8));
        float ht = hero ? (.105f + .246f * life) : rng.range(.039f, .224f) * life;
        float yaw = hero ? -.096f * age + .18f : rng.z() * .66f;
        V radial = cir(phi), tangent = cir(phi + pi * .5f);
        int rolls = hero ? 765 : group < 3 ? 230 : 67;
        V base{center.x, center.y, 1};
        for (int k = 0; k < rolls; k++) {
            float l = rng.z(), m = rng.z(), spin = rng.f();
            float lane = phi * 6 + spin * tau;
            float grow = ht * (.59f + .44f * spin + .14f * m);
            float q = width * (.93f + .18f * l);
            float alpha = rng.f();
            float phase = fract(rng.f() + age * (.19f + .285f * alpha));
            float fall = sin(pi * phase);
            float eject = hero ? sm(26.4f + .92f * l, 30.36f, t) * (.5f + .46f * l + .16f * m) : 0;
            float net = hero ? sm(26.f, 29.7f, t) : 0;
            V previous;
            int steps = hero ? 126 : 48;
            for (int j = 0; j <= steps; j++) {
                float v = float(j) / steps;
                float u = v * pi;
                float h = sin(u);
                float turn = u * (hero ? 3.1f : 1.71f) + age * 1.7f + lane;
                float side = q *
                                 (-.65f * cos(u) + .21f * m + .13f * l * cos(turn) +
                                  .21f * (h * 2 - .33f) * cos(turn * .38f - age - lane * .34f)) *
                                 h -
                             q * cos(u) * .72f + grow * yaw * h;
                side += q * .11f * m;
                float z = grow * h * (.92f + .086f * l * sin(turn)) - .5f * side * side - .012f;
                if (hero) {
                    float prom = expf(-sq((v - .42f + .109f * spin - .048f * m) * 4.1f));
                    side += q * h *
                            (.6f * sin(u * 1.53f + l * .1f) * life - .87f * eject + .31f * spin -
                             .46f * m * net);
                    z += prom * (.248f * eject * net + .039f * l) + h * m * .039f;
                    z += sin(v * 14 + age * 1.2f + 4 * spin) * .023f * h;
                }
                if (hero || group < 3) {
                    float fu = side * 14.4f, fv = (z - age * .041f) * 12;
                    float fp = h * (hero ? .028f : .010f);
                    float radial = 2.66f * noise(fu, fv);
                    float tt = 3.3f * noise(fv + radial * .31f, fu - .21f * age);
                    side += fp * (radial + .62f * noise(fv * 3 + 5.4f, fu * 2.8f)) * .42f;
                    z += fp * (.3f * tt + .25f * noise(fu * 3 + tt, fv * 2.3f));
                }
                z += .006f * h * noise(v * 32, spin * 21 + age * .79f);
                V p3 = radial * (1 + z) + tangent * side;
                V point = base + V{p3.x, -p3.y, 0} * radius;
                float flow = gl((v - phase) * 36);
                float lum = .48f + .44f * noise(turn, .18f * lane + age) + .14f * alpha;
                float f = (.074f + .83f * pow5(alpha)) * (1.24f - h * .61f) * (hero ? .807f : .53f) *
                          sm(.011f, .026f, z + .011f);
                if (group > 2) f *= .28f;
                if (hero) {
                    float eruption = sm(28.2f, 30.94f, t);
                    f *= (1.05f + .64f * cos(13 * v + age) + .35f * l) * (.9f - .72f * eruption) *
                         (.94f + .8f * noise(8 * v + age, 3 * spin));
                    f *= 1 - sm(29.f, 30.75f, t) * sm(.15f, .36f, h) * .93f;
                }
                V col = mix(V{1, .19f, .011f}, V{1, .585f, .091f}, flow * .56f + alpha * .35f);
                if (j > 0)
                    p.line(previous, point, col, bright * lum * (f + flow * fall * .15f * (1 - net * .8f)));
                if (flow > .88f && k % 4 == 0) p.disk(point, 1.69f, col * (.43f * flow * fall));
                previous = point;
            }
        }
    }
    // Ejected flecks move along bent trajectories, decelerating towards the apex.
    for (int i = 0; i < 14940; i++) {
        float u = rng.f(), a = angle + (i < 4500 ? .34f : pi) * rng.z(),
              v = fract(rng.f() + age * (.29f + .22f * u));
        float arc = v * (1 - v) * 4;
        float k = (.011f + .18f * pow5(u)) * arc;
        if (i < 1800) {
            k += .45f * sm(26.f, 30.f, t) * rng.f() * arc;
            a = angle + .025f - .25f * k + .14f * rng.z();
        }
        float b = a - .3f * k;
        V q = cir(-b, radius * (1 + k));
        p.disk(center + q, .37f + pow4(rng.f()) * 1.5f, apricot * (.45f * (1 - v) * u));
    }
    if (scan > 0) {
        // A bank of edge-on cells eclipses the lens.
#pragma omp parallel for
        for (int j = 0; j < p.h; j++)
            for (int i = 0; i < p.w; i++) {
                float a = (i + .5f - p.w * .5f) / p.h, b = (j + .5f - p.h * .5f) / p.h;
                float f = (a - .198f * b) * 5.95f;
                float block = sm(31.08f + .037f * floorf(f), 32.13f + .037f * floorf(f), t);
                float edge = abs(fract(f) - .5f) - block * .54f;
                V gold = V{1, .49f, .083f} * (block * gl(edge * 234) * 6 * sm(32.25f, 31.84f, t));
                p.at(i, j) = p.at(i, j) * sm(-.004f, .004f, edge) + gold;
            }
    }
}
} // namespace helium
