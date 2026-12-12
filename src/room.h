#pragma once
#include "hardware.h"
#include "space.h"
namespace zero {
inline void switchboard(Stage& s) {
    float t = s.t;
    float q = lin(4.5f, 11, t), op = ez(4.46f, 7.52f, t), close = ez(9.1f, 11.62f, t);
    float w = .446f + .19f * q + 1.89f * ez(4.55f, 10.55f, t) + .69f * close;
    float yaw = -.16f * op - .981f * sm(5, 10.8f, t), roll = -.19f * op + .41f * close;
    V look = V{1.61f * sm(6, 10.6f, t) + 2.33f * close, -.34f * op, .11f * op};
    V eye = look + ry(yaw) * rx(-op * .152f) * Z * (w * (2.21f - .48f * q));
    s.cam.aim(eye, look, w, roll);
    s.cam.aperture = 18 + 27 * op;
    s.cam.focus *= 1 - .068f * sm(6, 8.6f, t) - .088f * sm(8.6f, 11.1f, t);
    s.light.ambient = {.003f, .005f, .008f};
    s.light.fill = {.32f, .52f, .81f};
    s.light.rim = {1.04f, .37f, .081f};
    s.light.intensity = .83f;
    s.light.rotate = -.74f + .92f * q;
    s.light.blade = .92f - .28f * q - .84f * sm(6.5f, 10, t);
    s.light.travel = .5f - 3 * q;
    s.light.bounce = .49f;
    s.light.dark = .034f;
    s.bloom = .055f + .105f * sm(4.5f, 6.1f, t);
    s.grain = .69f;
    s.ao = 1.16f;
    s.exposure = .002f + .846f * sm(4.49f, 6.22f, t);
    s.contrast = 1.04f;
    Mat vent{Grille, {.049f, .061f, .076f}, .39f, .042f};
    Mat wire{Pipe, {.049f, .067f, .082f}, .33f};
    RNG rng{482};
    for (int j = -3; j < 4; j++) {
        float y = j * .957f;
        s.box({1.6f, y - .117f, -.341f}, {17, .925f, .53f}, pitch, .021f);
        s.box({1.6f, y + .299f, -.052f}, {17, .051f, .062f}, slate, .011f);
        s.box({1.6f, y - .552f, -.076f}, {17, .077f, .052f}, ink, .008f);
        s.box({-2.779f, y - .139f, -.073f}, {5.02f, .79f, .083f}, vent, .029f);
        s.box({-.148f, y - .128f, -.079f}, {.14f, .72f, .123f}, blueiron, .026f);
        s.box({.027f, y - .125f, -.049f}, {.251f, .764f, .062f}, graphite, .015f);
        s.box({.027f, y - .121f, -.014f}, {.211f, .69f, .022f}, pitch, .009f);
        for (int u = 0; u < 2; u++) {
            V p{0, y - .255f * u, 0};
            s.box(p - Z * .007f, {.139f, .214f, .027f}, ink, .011f);
            s.box(p + Z * .006f, {.111f, .185f, .022f}, obsidian, .009f);
            bool led = !u && !j;
            V c = led ? V{3.4f, 1.48f, .23f} * (1 / s.exposure)
                      : ((j == 2 && u) ? arc : apricot) * (.11f + .97f * sq(sin(t * 3.6f + j + u)));
            s.box(p + Z * .017f, {.0273f, .159f, .021f}, glow(c), .004f);
            for (int n = 0; n < 4; n++)
                s.box(p + V{.039f, (n - 1.5f) * .023f, .019f}, {.011f, .0025f, .002f},
                      n == 3 ? brass : graphite);
        }
        s.box({.239f, y - .13f, -.043f}, {.164f, .774f, .139f}, blueiron, .019f);
        s.push(V{.239f, y + .109f, .033f}, rx(pi * .5f));
        nut(s, {}, .051f, steel, 16);
        s.pop();
        for (int i = 0; i < 13; i++) {
            V p{.729f + i * .744f, y - .131f, 0};
            s.box(p - Z * .044f, {.692f, .774f, .09f}, graphite, .022f);
            s.box(p - Z * .006f, {.621f, .599f, .09f}, ink, .015f);
            s.box(p + Z * .018f, {.57f, .527f, .046f}, pitch, .009f);
            s.box(p + Y * .345f, {.371f, .012f, .004f}, nickel);
            float seed = rng.f();
            float led = fract(2 * t + seed + .21f * i);
            V col = seed > .36f ? apricot : spark;
            s.box(p + V{-.206f, .348f, .006f}, {.089f, .025f, .014f},
                  glow(col * (.07f + 1.47f * sm(.4f, .30f, led))));
            if (seed < .186f) {
                for (int h = 0; h < 13; h++)
                    s.box(p + V{(h - 6) * .032f, -.138f, .062f}, {.018f, .125f, .026f}, brass);
                continue;
            }
            s.box(p + Z * .125f, {.417f, .38f, .252f}, nickel, .025f);
            s.box(p + Z * .29f, {.445f, .413f, .231f}, seed > .91f ? copper : blueiron, .024f);
            for (int b = 0; b < 4; b++)
                s.box(p + V{0, 0, .444f + b * .043f}, V(.277f - b * .018f) * V{1, 1, .135f}, graphite,
                      .008f);
            s.box(p + V{0, .22f, .18f}, {.158f, .029f, .383f}, chrome, .01f);
            float width = rng.range(.046f, .088f);
            V root = p + Z * .573f;
            V end = root + V{2.3f + .71f * seed, -2.86f, 1.76f + seed};
            wire.a = 8.41f + .136f * i + .19f * abs(j);
            wire.b = seed;
            if (i < 13)
                hose(s, root, root + Z * (1.27f + .644f * rng.f()), end + V{-.89f, 1.56f, .56f}, end, width,
                     seed > .85f ? Mat{Pipe, {.37f, .061f, .006f}, .61f} : wire, 20);
        }
    }
}
inline void gallery(Stage& s) {
    float t = s.t;
    float b = lin(11, 16, t);
    float shape = ez(14.56f, 16.16f, t);
    float shift = shape * 24;
    s.bloom = .143f;
    s.halation = .078f;
    s.exposure = .68f;
    s.contrast = 1.035f;
    s.ao = .94f;
    s.grain = .63f;
    s.light.haze = .027f;
    s.light.fogColor = {.018f, .032f, .053f};
    s.light.ambient = {.005f, .009f, .021f};
    s.light.fill = {.34f, .57f, 1};
    s.light.rim = apricot;
    s.light.intensity = .6f;
    s.light.key = V{.58f, .72f, 1};
    s.light.rotate = 1.53f;
    s.light.bounce = .17f;
    s.light.blade = .75f - b;
    float ph = sm(10.64f, 13.9f, t);
    V eye{-.94f * (1 - ph), -.33f + .99f * ph, 5.2f - 11.5f * easeOut(10.81f, 18.f, t)};
    V target{.06f, eye.y + .24f - .31f * ph, -24.f};
    s.cam.aim(eye, target, (eye - target).len() / (1.06f + .34f * ph), -.206f + .31f * ph - .215f * shape);
    if (t >= 14.56f) {
        Stage a(t, s.w, s.quality, s.device);
        a.orbit();
        s.planet = a.planet;
        s.planet.light = 1.22f / s.exposure;
        s.planet.stars *= shape;
        s.planet.active = true;
        s.light.haze *= 1 - sm(14.1f, 15.8f, t);
        float h = sm(15.23f, 15.94f, t);
        s.exposure = mix(s.exposure, a.exposure, h);
        s.planet.light = 1.22f / s.exposure;
        s.cam.aim(eye, target, (eye - target).len() / s.planet.focal, -.206f + .31f * ph - .215f * shape);
        // Blend the lens at the moment the first shutters part.
        s.cam.focal = mix(1.4f, s.planet.focal, sm(14.56f, 15.68f, t));
    }
    RNG rng{85};
    for (float sign : {-1.f, 1.f}) {
        for (int r = 0; r < 19; r++) {
            float z = 5.5f - r * 1.56f, offset = (.97f + .03f * r) * shift;
            float dim = sm(1.f, .06f, shape);
            V pos{(2.1f + offset) * sign, 0, z};
            s.push(pos, ry(-sign * pi * .5f));
            s.box({0, 0, -.66f}, {1.49f, 4.16f, 1.27f}, pitch, .018f);
            s.box({0, .024f, -.06f}, {1.36f, 3.76f, .124f}, {Panel, {.031f, .045f, .053f}, .35f}, .018f);
            for (float side : {-1.f, 1.f}) {
                s.box({side * .709f, 0, .045f}, {.055f, 4.16f, .09f}, ink, .014f);
                s.box({side * .724f, 0, .096f}, {.013f, 4.13f, .008f}, nickel);
            }
            for (int j = 0; j < 21; j++) {
                float y = (j - 10) * .179f;
                s.box({.02f, y + .078f, .024f}, {1.332f, .015f, .049f}, ink);
                float active = .45f + .55f * sm(.08f, .05f, fract(rng.f() + t * 1.47f));
                float chase = gl((t - 11.4f - .082f * r - .012f * j) * 7) +
                              gl((t - 13.63f + .038f * r - .012f * j) * 13);
                V c = (rng.f() < .24f ? arc : apricot) * (dim * active * (.09f + 3 * pow4(rng.f()))) +
                      warm * (3.1f * chase);
                s.box({-.552f, y, .037f}, {.126f, .026f, .061f}, glow(c));
                s.box({.544f, y, .026f}, {.033f, .033f, .033f}, glow(apricot * (.31f + chase) * dim));
            }
            float intensity =
                dim * (.31f + .17f * sin(-t * 1.23f + r) + 3.51f * gl((t - 11.52f - .081f * r) * 3.5f));
            s.box({0, 2.08f, .24f}, {1.52f, .17f, .85f}, ink, .013f);
            s.box({0, 1.99f, .501f}, {1.29f, .021f, .104f}, glow(spark * (1.39f + intensity) * dim));
            s.box({0, -1.984f, .191f}, {1.53f, .18f, .62f}, blueiron, .018f);
            s.box({0, -1.905f, .52f}, {1.42f, .041f, .038f}, glow(arc * intensity));
            s.box({0, 2.33f, 1.05f}, {1.561f, .271f, 2.15f}, pitch);
            for (int j = 0; j < 7; j++) {
                s.box({0, 2.165f, .77f + j * .224f}, {1.558f, .054f, .066f}, j == 1 ? copper : graphite);
            }
            s.box({.742f, 2.081f, 1.18f}, {.047f, .14f, 1.89f}, ink);
            if (!(r % 2))
                s.box({0, 2.083f, 1.925f}, {1.34f, .093f, .127f}, glow(V{.68f, .87f, 1} * dim * 1.43f));
            s.pop();
        }
        s.push(V{sign * (1.401f + shift * 2), -2.17f, -9});
        s.box({}, {2.81f, .111f, 31.2f}, Mat{Window});
        s.pop();
    }
    for (float sign : {1.f, -1.f}) {
        s.push(V{(1.57f + 1.54f * shift) * sign, 0, -24.01f});
        s.box({}, V{3.14f, 5, .1f}, blueiron);
        for (int i = 0; i < 6; i++) {
            float r = 1.92f - .24f * i;
            s.box({sign * (r * .5f - 1.573f), 0, .1f + i * .055f}, {r, 2 * r, .078f}, i % 2 ? pitch : ink,
                  .014f);
        }
        s.box({sign * (-1.537f), 0, .52f}, {.022f, 1.26f, .05f},
              glow(apricot * (.16f + 3 * sm(13, 14.72f, t))));
        s.pop();
    }
}
} // namespace zero
void Stage::room() {
    if (t < 4.5f) {
        param[30] = 1;
        grain = .17f;
        bloom = .059f;
        halation = .02f;
        vignette = .13f;
    } else if (t < 11.f)
        zero::switchboard(*this);
    else
        zero::gallery(*this);
}
