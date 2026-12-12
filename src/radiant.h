#pragma once
#include "panels.h"
#include "eclipse.h"
#include "flow.h"
namespace radiant {
inline void coat(const Stage& s, Mat& m, V p, V uv, V& e, V& N) {
    float t = s.t;
    float u = uv.x + .181f * uv.y;
    float v = uv.y;
    float x = uv.x;
    float rail = v * 2.498f;
    float d0 = abs(rail - round(rail));
    float relief = .081f * cos(tau * rail) + .18f * gl((d0 - .183f) * 31);
    float iso = seam(rail, .022f, .03f);
    float den = seam(x * 33, .042f, .15f);
    float mottle = noise(x * 156, v * 129) * .038f + noise(x * 23, v * 2) * .034f;
    float f = gl(12 * d0), bead = gl((d0 - .115f) * 30);
    float lane = gl((p.x - (t - 78) * 9.f) * .4f);
    float b = gl((t - 82.91f - .042f * p.y - .044f * p.x) * 6.9f);
    float gate = wave(75.5f, 77.4f, 83.76f, 86.11f, t);
    float traverse = sm(76.47f, 79.63f, t - .063f * p.x - .029f * p.y);
    if (t > 89) gate = 0;
    float k = 1 - .63f * iso;
    m.albedo = mix(V{.54f, .543f, .514f}, V{.093f, .098f, .138f}, sat(f * 1.7f + bead)) *
               (k * (.84f + .036f * den + mottle - .41f * d0));
    m.kind = Porcelain;
    m.rough = .52f;
    float pipeFlow = .24f + .76f * gl((fract(u * .4f - t * .78f + round(rail) * .093f) - .5f) * 5);
    e = V{1, .225f, .037f} * (gate * ((iso * (.42f + 3.1f * pipeFlow) * traverse) +
                                      f * (.11f + .64f * lane) + .267f * sq(b) + b * f * 2.14f));
    if (t > 89) e = V{1, .41f, .041f} * (.098f * iso * sm(107.41f, 110.14f, t));
    float flatten = 0;
    if (t > 100) {
        float dist = (p - s.cam.eye).len();
        float pitch = dist / (s.h * s.cam.focal);
        float cosTheta = abs(dot(N, norm(p - s.cam.eye)));
        flatten = sm(.097f, .462f, pitch / (cosTheta + .026f));
        m.albedo = mix(m.albedo, V{.309f, .32f, .348f}, flatten);
        e = mix(e, V{.004f, .0016f, .0009f}, flatten);
    }
    N = norm(N + V{.007f * den, relief * (rail - roundf(rail)) * 8, .002f} * (1 - flatten));
}
inline void bank(Stage& s, int detail, float fold = 0) {
    float angle = fold * 1.453f;
    float width = 4.14f;
    for (int i = 0; i < 6; i++) {
        float z = width * .5f * sin(angle);
        s.push({(i + .5f) * width * cosf(angle), 0, z}, ry(angle * ((i % 2) ? 1.f : -1.f)));
        s.box({}, {4.076f, 9.97f, .127f}, ink, .031f);
        for (float j : {1.f, -1.f}) {
            if (detail || j > 0)
                s.rect(Z * (.069f * j), X * 1.996f, Y * 4.91f, {Pad, {.45f, .46f, .46f}, .53f, float(i)});
            s.box({j * 2.012f, 0, 0}, {.055f, 9.97f, .169f}, nickel);
            s.box({0, j * 4.933f, 0}, {4.07f, .063f, .182f}, steel);
            s.box({0, j * 4.949f, .085f}, {4.07f, .027f, .056f}, firegold);
            s.link({-2.043f, j * 5.08f, 0}, {2.043f, j * 5.08f, 0}, .087f, chrome);
            if (detail) {
                for (int k = 0; k < 17; k++) {
                    float x = (k - 8) * .229f;
                    s.box({x, j * 5.06f, .015f}, {.074f, .245f, .163f}, k % 4 ? nickel : graphite, .008f);
                }
                for (int k = -12; k <= 12; k++) {
                    float y = k * .4003f;
                    s.box({j * 1.968f, y, .092f}, {.106f, .091f, .043f}, graphite, .007f);
                    s.link({j * 1.95f, y, .117f}, {j * 2.17f, y, .117f}, .016f, copper, 6);
                    if (k % 4 == 0) {
                        s.box({j * 2.061f, y, .08f}, {.134f, .293f, .152f}, steel, .017f);
                        s.cyl({j * 2.068f, y, .16f}, .059f, .213f, ink, 8);
                        s.cyl({j * 2.068f, y, .16f}, .062f, .046f, firegold, 8);
                    }
                }
            }
        }
        s.pop();
    }
}
inline void build(Stage& s) {
    float t = s.t;
    if (t < 76.82f || t >= 83.545f) {
        s.param[30] = 1;
        s.bloom = .236f;
        s.grain = .55f;
        s.halation = .103f;
        s.planet.stars = .13f;
        s.exposure = 1;
        s.planet.starRoll = .2f * (t - 76);
        return;
    }
    float pull = ez(77.19f, 80.54f, t);
    float drift = lin(76.82f, 83.56f, t), flip = ez(81.66f, 83.94f, t);
    float h = expf(mix(.56f, 3.475f, pull) - .51f * flip);
    V at{mix(4.67f, 6.81f, pull) + flip * 3, 3.68f * pull - 3.68f * flip, 0};
    float tilt = .45f + .38f * drift + flip * .69f;
    V eye = at + ry(-.15f - .621f * pull + .601f * flip) * rx(-tilt) * Z * (h * (1.45f + .51f * pull));
    s.cam.aim(eye, at, h, .22f - .85f * pull + .72f * flip);
    s.cam.aperture = 8.f * (1 - pull);
    s.light.ambient = {.002f, .003f, .006f};
    s.light.rotate = 1.3f;
    s.light.blade = -.19f + .69f * drift;
    s.space = .89f;
    s.power = .64f * sm(83.54f, 81.85f, t);
    s.light.bounce = .061f;
    s.solar = norm(V{-.85f, .65f, .24f});
    s.earthward = norm(V{-.21f, -.27f, .81f});
    s.exposure = 1.04f;
    s.bloom = .16f;
    s.grain = .53f;
    s.halation = .073f;
    s.planet.stars = .601f;
    s.planet.starRoll = drift * .36f;
    s.push(V{}, Rot{});
    bank(s, 1);
    s.pop();
    for (float sign : {-1.f, 1.f}) {
        s.cyl({-.194f, sign * 3.29f, 0}, .207f, 3.47f, wrap, 12);
        s.box({-.524f, sign * 2.57f, 0}, {.33f, 5.18f, .419f}, graphite, .033f);
        truss(s, {0, sign * 5.429f, -.14f}, X * 24.84f, Y, .35f, 33, .051f, steel);
        s.box({-.26f, sign * 5.25f, 0}, {.583f, .946f, .542f}, wrap, .036f);
        s.box({-.301f, sign * 5.23f, 0}, {.671f, .15f, .698f}, ink, .028f);
        s.link(V{-.27f, sign * 5.13f, .434f}, V{24.81f, sign * 5.13f, .434f}, .081f, firegold);
        s.link(V{-.318f, sign * 4.72f, -.36f}, V{24.84f, sign * 4.72f, -.36f}, .076f, steel);
        for (int i = 0; i <= 6; i++) {
            s.box({4.14f * i, sign * 5.15f, .07f}, {.136f, .644f, .731f}, graphite, .012f);
            s.box({4.14f * i, sign * 5.14f, .43f}, {.241f, .236f, .169f}, nickel, .024f);
        }
    }
}
inline void conduit(Plate& p, const Stage& s) {
    float t = s.t;
    if (t < 74.41f || t > 78.62f) return;
    float advance = sm(74.42f, 75.29f, t), exit = ez(75.34f, 77.946f, t);
    float energy = sm(78.58f, 77.01f, t);
    float scale = t < 75 ? sm(75.f, 74.65f, t) : t > 76.8f ? sm(76.81f, 77.91f, t) : 0;
    if (t < 75.f || t >= 76.815f)
        for (auto& v : p.pix)
            v *= scale;
    RNG rng{4224};
    V cn{p.w * .5f, p.h * .5f, 1};
    if (t < 75) cn = p.project(s.cam, {3.22f, 0, .368f});
    const float slope = sm(74.76f, 75.02f, t);
    cn = mix(cn, V{p.w * .5f, p.h * .5f, 1}, slope);
    float opacity = sm(74.46f, 75, t);
    for (int j = 0; j < 460; j++) {
        float phase = (j + .5f) / 460;
        float f = rng.f(), brightness = .017f + .41f * pow4(f);
        float rad = phase * tau + 2.32f * (t - 75);
        float speed = .58f + .17f * f;
        float hot = fract(rng.f() - speed * t);
        float white = pow4(rng.f());
        float fine = rng.z();
        V prev{};
        int steps = 124;
        for (int k = 0; k <= steps; k++) {
            float u = k / float(steps);
            float o = rad + u * 4.8f + .82f * sin(t * 2 + u * 3 + phase * 3);
            float r = cube(u) * 1.36f + .051f + .098f * sin(.71f * t) * advance;
            r = (r + .058f * pow4(u) * sin(5.0f * rad + u * 9)) * (.47f + .53f * advance);
            float drift = t * 3.11f + f * .47f - u * 14;
            V v = cir(o, r);
            v.x += .183f * sin(u * 4 + t * 3) * u;
            v.y += .076f * cos(u * 7 + t * 2) * u;
            float row = (phase - .5f) * 1.43f;
            float x = (u - .5f) * 2.36f;
            float y = (row + .212f * x);
            float bunch = sin(t * 3 - u * 9 + phase * 7) * .29f + sin(t * 2 + phase * 4) * .09f;
            V flat{x, y + .31f * bunch * (1 - exit) + fine * .002f, 0};
            V point = cn + (mix(v, flat, exit) + V{0, bunch * .37f * 4 * exit * (1 - exit), 0}) * p.h;
            float flash = gl((u - hot) * 84);
            float a = 1.62f * brightness * (.71f + .28f * cos(drift)) * (.5f + .86f * exit);
            float amount = a * energy * opacity * sm(-.03f, .07f, u);
            V c = mix(V{1, .138f, .012f}, V{1, .702f, .285f}, white);
            if (k > 0) p.line(prev, point, c, amount * (1 + 6 * flash));
            if (flash > .53f) p.disk(point, 1.78f, c * (flash * amount * 4));
            prev = point;
        }
    }
    if (t > 74.92f) pin(p, cn, 2.16f, hit(t, 74.924f, .061f) * 3.26f, vanilla);
}
inline void radiation(Plate& p, const Stage& s) {
    float t = s.t;
    if (t < 82.18f) return;
    float emit = sm(82.19f, 83.86f, t);
    float pulse = gl((t - 83.86f) * 3);
    float roll = ez(83.02f, 86.4f, t);
    float fall = ez(86.57f, 89.13f, t);
    float shrink = ez(87.79f, 89.04f, t);
    float age = t - 83.66f;
    if (t < 83.55f)
        for (auto& v : p.pix)
            v *= sm(83.51f, 82.16f, t);
    Camera c;
    V look = {0, .13f + roll * .04f, 0};
    V dir = ry(roll * 1.71f + .03f * age) * rx(-.148f - .34f * sin(roll * pi) + .21f * roll) * Z;
    c.aim(look + dir * (10.5f - 2.54f * roll), look, 4.32f - 1.67f * roll + .94f * fall,
          .026f - .35f * roll + .36f * fall);
    RNG rng{841793};
    V center{p.w * .5f, p.h * .5f, 1};
    float width = 1.05f - .696f * shrink;
    for (int j = 0; j < 378; j++) {
        float f = j / 377.f;
        float depth = (f - .5f) * 5;
        float seed = rng.f();
        float power = .09f + .41f * pow5(rng.f());
        float shift = rng.f();
        float target = fract(shift + .37f * age);
        float ph = tau * (f * 3.7f - age * .59f);
        float phaseOffset = f * 3.1f;
        float h = sin(pi * f);
        V prev;

        constexpr int n = 186;
        for (int i = 0; i <= n; i++) {
            float u = i / float(n), x = (u - .5f) * 8.6f;
            float A = ph + 1.17f * x + .27f * sin(x * 3 + age);
            float swing = sin(A * 1.08f + cos(A * .63f - age * .37f));
            float L = wave(.02f, .26f, .74f, .98f, u);
            float bank = expf(-sq((x - 1.86f * sin(age + f * 3)) * .65f));
            float wave0 = sin(phaseOffset + age * 2.16f - 2.06f * x + .72f * cos(depth * 2.38f));
            float ty =
                (.09f + swing * .36f + .853f * bank * wave0) * h + .31f * sin(.67f * x + depth + age);
            float z = (x * .46f + cos(A) * .39f) * h + depth;
            V world{x, ty * emit - .33f * (1 - emit), mix(depth, z, roll)};
            V point = p.project(c, world);
            float turn = (.23f + fall * 1.29f) * (x + (f - .5f) * .92f) - age;
            float rad = .208f + .028f * f - .042f * sm(.12f, .00f, f) + .016f * pow4(cos(f * 19));
            V loop = V{cosf(turn) * rad, (f - .5f) * .718f + .036f * sin(turn), 0};
            loop.x *= width * 2;
            V end = center + loop * p.h;
            point = mix(point, end, fall);
            float m = (.15f + .91f * h) * L;
            float nr = gl((target - u) * 76);
            float dot = pow4(sat(.41f + .56f * sin(A * 2 + f * 18)));
            float bright = (.32f + .48f * dot + .46f * bank + 1.6f * nr) * (.76f + .87f * pulse);
            float traverse =
                wave(83.26f, 83.67f, 84.52f, 84.96f, t) * gl((u - (.47f + .88f * (t - 83.939f))) * 13);
            float burst = hit(t, 83.831f, .31f);
            float a =
                power * bright * m * emit * (1.12f + 1.54f * roll - .67f * fall + traverse * 4.2f + burst);
            float sharp = g((point.z - c.focus) * 1.26f) * (1 - fall);
            V c0 = mix(V{1, .063f, .011f}, V{1, .481f, .105f}, sm(.01f, .89f, bank + .3f * dot));
            c0 = mix(c0, mix(V{.85f, .129f, .081f}, V{1, .853f, .603f}, .5f + .44f * wave0),
                     roll * (.61f + .26f * sharp));
            c0 = mix(c0, V{1, .27f, .059f}, fall * .51f);
            c0 = mix(c0, V{1, .85f, .61f}, .712f * traverse);
            if (nr > .81f && seed > .68f) {
                float dot = (nr - .81f) * 5.26f;
                p.disk(point, 5.2f, c0 * (dot * a * .15f));
                p.disk(point, 1.29f, warm * (dot * a * 1.36f));
            }
            if (i > 0) p.line(prev, point, c0, a * (.39f + .91f * sharp + .62f * fall));
            if (nr > .39f) p.disk(point, .91f + 1.73f * seed, warm * (.63f * nr * a));
            prev = point;
        }
    }
}
inline void paint(Plate& p, const Stage& s) {
    if (s.t >= 70 && s.t < 75) coolant::photons(p, s);
    conduit(p, s);
    if (s.t > 78.41f && s.t < 82.47f) {
        float h = wave(79.21f, 79.85f, 81.54f, 82.14f, s.t);
        engraved::caption(p, 12, 13, 145, 305, h, 1.03f);
        engraved::caption(p, 14, 15, 145, 462, h, 1.03f);
        titles::write(p, 26, 145, 553, spark * h * .51f, 1, -1);
    }
    radiation(p, s);
}
} // namespace radiant
