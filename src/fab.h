#include "process.h"
namespace lab {
// Staggered routing fronts. Contacts on the lower tier actually line up
// with the next tier's studs. The signal then traverses both directions.
void routes(Stage& s) {
    float t = s.t;
    if (t < 26.28f) return;
    for (int j = -8; j <= 8; j++) {
        float z = j * period;
        for (int b : {-1, 1}) {
            float q = ez(26.56f + .12f * j + .077f * b, 27.95f + .125f * j + .101f * b, t);
            if (q < .02f) continue;
            float l = q * 25, x = (l * .5f - 12.5f) * b;
            float center = z + b * .496f;
            float h = 1.401f;
            Mat lane = {Lane, copper.albedo, .181f, 0, float(j * 2 + b)};
            s.box({x, h, center}, {l, .178f, .255f}, lane, .022f);
            s.box({x, h + .092f, center}, {l, .023f, .168f}, lane, .005f);
            for (float a : {-1.f, 1.f})
                s.box({x, h + .082f, center + a * .135f}, {l, .031f, .011f}, graphite);
            s.box({x + b * l * .5f, h + .015f, center}, {.047f, .172f, .237f}, glow(warm * 3));
            for (int i = -6; i <= 6; i++) {
                if ((i + j + b + 22) % 3 == 0) continue;
                float k = i * pitch + .514f * b;
                float active = deploy(t, 27.33f + .056f * i + .082f * j, .39f);
                if (active < .002f || b * (k - x) > l * .5f - .044f) continue;
                int n = abs(i) + abs(j) < 6 ? 14 : 6;
                s.cyl({k, 1.523f, center}, .113f, .044f, steel, n, .006f);
                s.cyl({k, 1.503f + .135f * active, center}, .078f, .27f * active, brass, n);
                s.cyl({k, 1.505f + .27f * active, center}, .109f, .034f, copper, n);
            }
        }
    }
    for (int i = -6; i <= 6; i++) {
        for (int b : {-1, 1}) {
            float x = i * pitch + b * .514f;
            for (int j = -2; j <= 2; j++) {
                float start = j * period * 3 - 1.382f * period;
                float stop = start + period * (2.97f - .11f * randf(i * 152 + j * 77 + b));
                float v = deploy(t, 27.52f + .082f * i + .131f * j + .043f * b, .66f);
                if (v < .018f) continue;
                float h = 1.89f + .69f * (1 - v);
                V p = {x, h, (start + stop) * .5f};
                Mat m = {Lane, mix(steel.albedo, copper.albedo, .58f + .32f * b), .27f, 1, float(i)};
                s.box(p, {.278f, .21f, (stop - start) * v}, m, .031f);
                s.box(p + Y * .109f, {.193f, .014f, (stop - start) * v}, m);
                for (int d : {-1, 1}) {
                    s.box(p + Y * .106f + X * (d * .132f), {.014f, .024f, (stop - start) * v}, chrome);
                    if (v > .43f) {
                        V q = {x, h + .12f, (d == 1 ? start : stop) - d * .256f};
                        s.box(q, {.366f, .069f, .38f}, m, .029f);
                        s.cyl(q + Y * .038f, .13f, .042f, obsidian, 14, .007f);
                        s.cyl(q + Y * .066f, .097f, .024f, nickel, 14, .004f);
                    }
                }
            }
        }
    }
}
void array(Stage& s) {
    float t = s.t;
    if (t < 21.65f) return;
    s.box({0, -.252f, 0}, {66, .19f, 66}, graphite);
    if (t < 22.78f) return;
    int rx = t < 23.85f || t > 27.6f ? 6 : 4;
    int rz = t < 23.85f || t > 27.6f ? 7 : 5;
    for (int i = -rx; i <= rx; i++)
        for (int j = -rz; j <= rz; j++) {
            V p = {i * pitch, .18f, j * period};
            bool macro = (p - s.cam.eye).len() < 6.21f && t < 28.23f;
            macro |= abs(i) < 3 && abs(j) < 3 && t < 28.7f;
            V rel = s.cam.project(p);
            if (t > 23.34f && t < 27.32f &&
                (rel.z < -.44f || abs(rel.x) > 2.1f + 3 / max(.1f, rel.z) ||
                 abs(rel.y) > 1.6f + 3 / max(.1f, rel.z)))
                continue;
            cell(s, i, j, macro);
        }
    routes(s);
}
} // namespace lab
void Stage::fab() {
    using namespace lab;
    chapter = 3;
    float surge = sm(21.5f, 22.38f, t), base = ez(22.89f, 24.23f, t);
    float travel = ez(23.48f, 25.36f, t), lift = ez(25.09f, 27.34f, t);
    float turn = ez(26.66f, 28.6f, t), up = ez(28.42f, 30.49f, t);
    light.ambient = {.0032f, .006f, .0091f};
    light.sky = {.038f, .081f, .099f};
    light.rotate = -.459f + .294f * (t - 21.5f) + .37f * lift;
    light.blade = -.91f + 1.31f * sin((t - 21.5f) * 1.47f);
    light.travel = .91f * cosf(t * 1.57f);
    light.key = mix(frost, warm, .218f + .24f * lift);
    light.fill = frost * .921f;
    light.rim = mix(warm * 1.17f, mix(frost, honey, .56f) * .76f, base);
    light.low = mix(V{.03f, .126f, .184f}, ember * .24f, turn);
    light.intensity = .54f + .3f * surge;
    light.bounce = .76f;
    light.shadow = .79f;
    light.dark = .072f;
    light.haze = .084f * surge - .045f * base + .027f * lift - .055f * up;
    light.fogColor = {.004f, .009f, .016f};
    bloom = .124f;
    halation = .078f;
    contrast = 1.085f;
    exposure = .891f - .189f * surge + .057f * base;
    ao = 1.29f;
    grain = .84f;
    vignette = .58f;
    float y = path(t, {{21.5f, 40.57f, -64},
                       {22, 23, -19.7f},
                       {22.31f, 17.4f, -17.7f},
                       {22.9f, 7.4f, -15.2f},
                       {23.13f, 4.36f, -11.3f},
                       {23.58f, 1.27f, -2.86f},
                       {24.2f, .551f, -.14f}});
    float phase =
        pi * .5f + .61f * ez(22.51f, 24.6f, t) - .74f * travel - 1.09f * lift - 1.1f * turn - .321f * up;
    float pitchAngle = pi * .4997f - .209f * wave(21.9f, 22.57f, 22.93f, 23.47f, t) - 1.389f * base +
                       .249f * travel - .127f * lift + .387f * turn + .879f * up +
                       .099f * wave(24.32f, 25.04f, 25.44f, 26.09f, t);
    float roll = .075f - .21f * surge - 1.13f * ez(21.86f, 23.02f, t) + 1.21f * ez(22.79f, 24.11f, t) +
                 .11f * travel - .18f * lift + .26f * turn - .157f * up;
    float H = path(t, {{21.5f, 11.225f, -40.4f},
                       {22, 4.79f, -.92f},
                       {22.65f, 4.09f, -1.65f},
                       {23.14f, 2.97f, -2.17f},
                       {24.05f, 1.049f, -.233f},
                       {24.7f, .941f, 0},
                       {25.42f, 1.31f, .789f},
                       {26.56f, 1.96f, .44f},
                       {27.32f, 2.72f, 1.6f},
                       {28.15f, 4.6f, 2.65f},
                       {28.97f, 6.29f, 2.62f},
                       {29.6f, 8.81f, 6.78f},
                       {30.5f, 15.23f, 5.81f}});
    float length =
        H * (1.565f - .441f * surge + .736f * base + .49f * travel - .62f * lift - .48f * turn + .25f * up);
    V arm = xz(phase, cosf(pitchAngle)) + Y * sinf(pitchAngle);
    V p = Y * y - arm * length;
    float targetElev = .246f + .322f * travel + .453f * lift + .59f * turn + .319f * up +
                       .084f * wave(24.4f, 25.11f, 25.39f, 25.82f, t);
    V goal = V{-.71f, targetElev, 1.197f} * (1 - travel) + V{.042f, targetElev, -.112f} * travel;
    goal += V{.4f, 0, -.18f} * lift + V{-.442f, 0, .292f} * turn;
    p = mix(p, goal, ez(23.08f, 24.03f, t));
    cam.aim(p + arm * length, p, H, roll);
    cam.aperture = 35 - 12 * surge + 6 * base + 4 * travel - 4 * turn - 23 * up;
    cam.focus = length - (.17f * base - .092f * travel + .179f * lift) * (1 - turn);
    param[12] = surge;
    if (t < 23.54f) {
        roof(*this);
        levels(*this);
    }
    lab::array(*this);
}
