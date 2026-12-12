#pragma once
#include "relay.h"
#include "decode.h"
namespace surveyor {
using bus::offwhite;
using relay::R;
constexpr V terminal{.775f, .831f, .549f};
// The remote sensing bus has a long, baffled downward looking telescope.
// A second, smaller telescope is free to track the computing node.
inline void observer(Stage& s, float cant) {
    s.box({}, {1.461f, 1.912f, 1.327f}, ink, .117f);
    s.box({0, .321f, 0}, {1.527f, 1.21f, 1.385f}, wrap, .106f);
    s.box({0, .818f, 0}, {1.58f, .263f, 1.431f}, offwhite, .014f);
    s.box({0, -.535f, 0}, {1.561f, .683f, 1.413f}, bus::blanket, .026f);
    s.cyl({0, .98f, 0}, .633f, .11f, slate, 24, .022f);
    s.cyl({0, 1.057f, 0}, .548f, .074f, offwhite, 24, .011f);
    s.cyl({0, 1.113f, 0}, .312f, .051f, ink, 25, .011f);
    for (int j : {-1, 1}) {
        for (int k : {-1, 1}) {
            float x = .695f * j, z = .661f * k;
            s.box({x, 0, z}, {.123f, 1.929f, .125f}, nickel, .009f);
            s.link({x * .888f, -1.261f, z * .94f}, {x * .888f, .914f, z * .94f}, .036f, firegold, 8);
            s.link({x, -.851f, z}, {x * .61f, -1.622f, z * .61f}, .056f, steel, 8);
            if (k > 0) {
                s.box({x * .79f, -.472f, .71f}, {.129f, .637f, .116f}, silver);
                s.box({x * .79f, .335f, .71f}, {.129f, .712f, .116f}, ink, .024f);
                for (int m = 0; m < 3; m++)
                    s.box({x * .79f, .17f + .15f * m, .769f}, {.077f, .089f, .025f},
                          m % 2 ? electrum : nickel);
            }
        }
        s.box({0, j * .432f, .717f}, {.804f, .589f, .078f}, j > 0 ? ink : nickel, .016f);
        for (int i = -3; i <= 3; i++)
            s.box({i * .094f, j * .432f, .761f}, {.037f, .526f, .028f}, j > 0 ? graphite : ink);
        s.box({0, j * .102f, .743f}, {1.024f, .087f, .078f}, ink, .009f);
        for (int i = -4; i <= 4; i++)
            s.box({i * .102f, j * .102f, .791f}, {.064f, .046f, .009f},
                  i == 0 ? glow(vanilla * .83f) : nickel);
        s.push({0, .083f, -.061f}, j > 0 ? Rot{} : rz(pi));
        s.link(X * .53f, X * 1.46f, .122f, steel, 18);
        s.box(X * 1.03f, {.341f, .458f, .422f}, ink, .037f);
        s.box(X * 1.184f, {.114f, .51f, .533f}, bus::blanket, .028f);
        s.push({1.414f, 0, 0}, rx(j * -.371f));
        for (int k = 0; k < 3; k++) {
            s.push({.623f + k * 1.258f, 0, 0}, ry(k == 0 ? .012f : 0), .251f);
            // A shorter pair of photovoltaic wings, on the same fasteners.
            s.box({0, 0, -.093f}, {4.849f, 7.227f, .127f}, ink);
            s.rect({}, X * 2.323f, Y * 3.489f, {Cell, {.09f, .231f, .517f}, .31f, float(81 + k + j * 15)});
            for (int a : {-1, 1}) {
                s.box(Y * (a * 3.557f), {4.881f, .157f, .201f}, nickel, .019f);
                s.box(X * (a * 2.364f), {.117f, 7.213f, .208f}, steel, .016f);
                s.box({a * 1.182f, 0, .069f}, {.048f, 7.044f, .064f}, brass);
                for (int h = -1; h <= 1; h++)
                    s.cyl({a * 2.467f, h * 3.351f, .017f}, .141f, .382f, h ? firegold : ink, 12);
            }
            s.box(Z * .022f, {4.851f, .074f, .097f}, steel);
            s.pop();
        }
        s.pop();
        s.pop();
    }
    s.push({0, -1.747f, 0}, rx(pi * .5f), .578f);
    firefly::scope(s, true, .015f, .8f);
    s.pop();
    s.band({}, .713f, -.91f, .656f, -1.274f, wrap, 16);
    s.band({}, .657f, -1.27f, .659f, -1.823f, graphite, 48);
    for (int i = 0; i < 9; i++)
        s.band({}, .697f, -1.309f - i * .061f, .641f, -1.337f - i * .061f, i % 3 ? ink : nickel, 52);
    for (int j : {-1, 1}) {
        s.link({-.53f, .793f, .53f * j}, {-.64f, 1.82f, .73f * j}, .021f, nickel);
        s.sphere({-.64f, 1.82f, .73f * j}, V(.041f), steel, 8, 6);
    }
    s.link({.671f, .461f, .423f}, terminal, .19f, steel, 12);
    s.box(terminal, {.551f, .466f, .522f}, ink, .043f);
    s.push(terminal, ry(cant));
    s.cyl({}, .246f, .615f, nickel, 24, .018f);
    s.push(Z * .389f, Rot{}, .329f);
    firefly::scope(s, true, 1.f, 1.f);
    s.pop();
    s.aux[0] = s.world(Z * .426f);
    s.aux[1] = s.rot * Z;
    s.pop();
}
inline void set(Stage& s) {
    float t = s.t;
    float arrive = ez(118.994f, 120.38f, t);
    float move = sm(119.198f, 122.514f, t);
    float launch = ez(121.06f, 123.25f, t);
    float out = sm(121.722f, 123.623f, t);
    float f = 1.727f + .343f * (1 - arrive) - .704f * move + .232f * launch;
    s.space = .946f;
    s.exposure = .858f;
    s.light.bounce = .07f;
    s.light.dark = .041f;
    s.light.shadow = .903f;
    s.bloom = .175f;
    s.halation = .084f;
    s.grain = .431f;
    s.solar = norm(V{-.617f, .803f, .463f});
    s.earthward = norm(V{.142f, -.873f, -.3f});
    s.power = .77f + .416f * move;
    s.light.rotate = .78f * move;
    s.light.blade = -.931f + 1.821f * move;
    float d = 2.152f - .992f * arrive;
    float tilt = mix(asinf(R / d) - .149f / 2.07f, asinf(1 / d) + (.307f + .34f * launch) / f, arrive);
    s.planet.set(s.w, f, d, tilt, .042f + .43f * move + .19f * launch, 2.379f + .17f * arrive,
                 .399f - .358f * move, -.78f + .52f * arrive, norm(V{-.53f, .87f, -.284f - .24f * move}));
    s.planet.stars = 1.1f;
    s.planet.starRoll = .074f + .329f * move;
    s.planet.light = 1.619f - .622f * arrive;
    float cant = .21f + 1.127f * ez(119.f, 120.999f, t);
    if (t < 123.02f) observer(s, cant);
    float el = -.621f + .806f * move - .181f * launch;
    float yaw = -.14f + .902f * move - .533f * launch;
    float roll = -.014f - .263f * move + .277f * launch;
    V back = ry(yaw) * rx(-el) * Z;
    V right = norm(cross(Y, back));
    V up = cross(back, right);
    V ax = right * cosf(roll) + up * sinf(roll);
    V ay = up * cosf(roll) - right * sinf(roll);
    float h = expf(mix(4.852f, 1.794f, arrive) - .594f * move + .32f * out);
    V cent = mix(V{}, s.aux[0], sm(120.302f, 121.852f, t));
    cent += ax * ((.529f * (1 - arrive) + .105f * arrive + .751f * launch + 1.22f * out) * h);
    cent += ay * ((.003f * (1 - arrive) - .116f * arrive + .114f * move) * h);
    s.cam.aim(cent + back * (f * h), cent, h, roll);
    s.param[0] = launch;
    s.param[1] = out;
    s.param[2] = move;
    s.cam.aperture = 4.6f * move;
    if (t > 123.02f) {
        s.param[30] = 1;
        s.planet.stars = .114f;
    }
}
inline void transmission(Plate& p, const Stage& s) {
    float t = s.t, launch = s.param[0], move = s.param[2];
    const bool unpack = t >= 124;
    if (unpack) {
        launch = 1;
        move = 1;
    }
    V a = p.project(s.cam, s.aux[0]), b = p.project(s.cam, s.aux[0] + s.aux[1] * 2.74f);
    if (t < 120.904f) {
        float blink = sm(120.01f, 119.003f, t);
        pin(p, a, 1.41f + 1.128f * blink, (1.37f + 2.71f * blink) * sm(120.904f, 120.227f, t), vanilla,
            .197f);
        if (t < 119.702f) {
            float k = sm(119.68f, 119.0f, t);
            V p0{p.w * .447f, p.h * .341f, 1};
            pin(p, p0, 2.f, .69f * k, spark, -.19f);
        }
    }
    float fire = sm(120.449f, 121.017f, t);
    if (fire <= 0) return;
    float fade = sm(123.018f, 121.93f, t);
    if (!unpack)
        for (auto& c : p.pix)
            c *= fade;
    V v = norm(V{b.x - a.x, b.y - a.y, 0});
    V cen{p.w * .5f, p.h * .5f, 1};
    // Change scale as the camera crosses the beam. Under the microscope
    // one stroke resolves into individual paths of radiance.
    float lift = sm(121.53f, 122.784f, t);
    float growth = ez(122.04f, 124.48f, t);
    float align = sm(121.361f, 123.f, t);
    v = mix(v, X, align);
    V perp{-v.y, v.x, 0};
    float dist = (cen.x - a.x) / max(.31f, v.x);
    V center = mix(a + v * dist, cen, sm(122.082f, 122.933f, t));

    float r = dot(a - center, v) / p.h;
    if (t > 121.93f) r = mix(r, -2.f, sm(121.93f, 122.86f, t));
    float finish = r + 4.64f * sm(120.791f, 121.583f, t);
    float stroke = wave(120.69f, 121.02f, 122.416f, 123.51f, t);
    if (t < 122.92f) {
        firefly::caustic(p, a, fire * (1.311f + 3.912f * gl((t - 120.94f) * 5.1f)) * (1 - launch), warm);
        if (t < 121.62f) pin(p, center + v * (finish * p.h), 2.9f, stroke * 4.3f, vanilla);
    }
    RNG rng{476129};
    for (int j = 0; j < 387; j++) {
        float g = j / 386.f - .50f;
        float amp = .04f + .451f * pow5(rng.f());
        float d = rng.f(), freq = rng.f();
        float shift = rng.z();
        float hue = rng.f();
        float width = .00071f + .059f * lift + .77f * growth;
        float heat = fract(freq + (t - 121.8f) * (.75f + .56f * d));
        V color = mix(V{1, .272f, .049f}, V{1, .892f, .65f}, hue);
        V last;
        int steps = unpack ? 493 : 143;
        for (int i = 0; i <= steps; i++) {
            float l = float(i) / steps;
            float x = mix(max(-1.085f, r), min(1.085f, finish), l);
            if (finish <= r || x < r || x > finish) continue;
            float q = .5f + x * .461f;
            float u = 3.88f * x - 5.5f * (t - 122.675f) + g * 5.89f;
            float crest = sin(u + shift * .152f + sin(4.09f * g + 2.82f * t));
            float near = gl((q - heat) * 91);
            float y = width * g + lift * (.073f + .095f * growth) * crest * sin(pi * (g + .5f));
            y += lift * (.031f * shift * sin(2.35f * x + t * 3.1f + freq) + .011f * crest) *
                 sin(6.54f * x + g * 2.9f + 4.12f * t);
            V point = center + v * (x * p.h) + perp * (y * p.h);
            point.z = 1;
            float pulse = gl((q - .76f * (t - 122.01f)) * 32);
            float vis = mix(.049f, .26f, sm(121.761f, 122.921f, t)) + .72f * growth;
            float bring = amp * fire * vis * (1 + .69f * move * lift) * (1 + near * 4.74f + pulse * 2);
            V c = mix(color, spark, clamp(growth * (.47f + g), 0.f, 1.f));
            if (unpack) {
                float clock = t + .691f * g - .256f * x;
                float lock = ez(123.766f, 125.431f, clock) * sm(124.f, 124.707f, t);
                float gleam = gl((clock - 125.014f) * 7.43f);
                V mark = valley::mapping(s, x, g * 1.36f);
                point = mix(point, mark, lock);
                bring *= sm(126.19f, 125.179f, clock) * (1 + 1.87f * gleam);
                float reading =
                    wave(124.584f, 124.931f, 125.898f, 126.27f, t) * gl((clock - 125.355f) * 32);
                bring *= 1 + reading * 6.1f;
                if (reading > .5f && hue > .691f) p.disk(point, 1.95f, vanilla * reading * .63f);
                c = mix(c, mix(spark, vanilla, hue), lock);
            }
            if (i > 0) p.line(last, point, c, bring);
            if (near > .45f && lift > .1f) p.disk(point, 1.921f, c * bring * near * 2);
            last = point;
        }
    }
}
} // namespace surveyor
