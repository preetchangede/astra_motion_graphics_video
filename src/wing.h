#pragma once
#include "hardware.h"
#include "font.h"
#include "space.h"
#include "../build/orbit.h"
namespace wing {
// Four arrays. Forty rectangular leaves, each with 4.63 x 13.50 metres of active cells.
constexpr float width = 4.78f, height = 13.65f, step = 4.86f;
inline void leaf(Stage& s, int seed, int detail) {
    Mat front{Cell, {.021f, .046f, .275f}, .172f, float(seed)};
    s.box({0, 0, -.059f}, {width, height, .107f}, ink);
    s.rect({}, X * 2.315f, Y * 6.75f, front);
    if (detail < 0) return;
    for (float i : {-1.f, 1.f}) {
        s.box(X * (i * 2.358f), {.088f, 13.615f, .124f}, silver, detail ? .006f : 0);
        s.box(Y * (i * 6.801f), {4.779f, .102f, .141f}, steel, detail ? .008f : 0);
        s.box(X * (i * 2.291f) + Z * .012f, {.032f, 13.48f, .018f}, firegold);
        if (detail) {
            s.box({i * 2.37f, 0, .073f}, {.014f, 13.61f, .011f}, electrum);
            for (int k = -6; k <= 6; k++)
                s.box({i * 2.33f, k * 1.08f, .081f}, {.051f, .164f, .041f}, graphite);
            s.link({2.315f * i, -6.74f, -.12f}, {-2.315f * i, 6.74f, -.12f}, .021f, firegold);
            for (int j = -2; j <= 2; j++) {
                float y = j * 3.18f;
                s.box({i * 2.327f, y, .061f}, {.291f, .245f, .074f}, ink, .013f);
                s.cyl({i * 2.429f, y, .006f}, .113f, .282f, electrum, 14, .015f);
                s.cyl({i * 2.429f, y, .006f}, .129f, .103f, slate, 14);
                s.cyl({i * 2.429f, y + .137f, .006f}, .126f, .042f, chrome, 14);
            }
        }
    }
    for (int j = -2; j <= 2; j++) {
        s.box(Y * (j * 2.25f) + Z * .011f, {4.64f, .046f, .061f}, detail ? silver : ink);
        if (detail)
            for (float sign : {-1.f, 1.f})
                s.box(Y * (j * 2.25f + sign * .054f) + Z * .003f, {4.64f, .016f, .013f}, firegold);
    }
    s.box({0, 0, .003f}, {.048f, 13.61f, .041f}, electrum);
}
inline void ribbon(Stage& s, int seed, float fold, float turn, int detail) {
    s.push({}, rx(turn));
    float angle = fold * 1.471f;
    float a = step * cosf(angle), z = step * sinf(angle);
    for (int j = 0; j < 10; j++) {
        s.push(V{(j + .5f) * a, 0, -z * .5f}, ry(j % 2 ? -angle : angle));
        leaf(s, j + seed, detail);
        s.pop();
    }
    for (float sign : {-1.f, 1.f}) {
        V start{0, sign * (height * .5f + .27f), 0}, end = start + X * (a * 10);
        s.link(start, end, .143f, silver);
        s.link(start + Z * .172f, end + Z * .172f, .032f, firegold);
        for (int j = 0; j <= 10; j++) {
            V p = start + X * (j * a);
            s.box(p, {.25f, .35f, .38f}, blueiron, detail ? .043f : 0);
            s.link(p, p - Z * (j % 2 ? z : .24f) - Y * (sign * .22f), .058f, steel);
        }
    }
    s.pop();
}
inline void foil(Stage& s) {
    s.space = .84f;
    s.solar = norm(V{.08f, .23f, 1});
    s.earthward = norm(V{.4f, -1, -.61f});
    s.light.ambient = {.003f, .004f, .007f};
    s.light.rotate = -.03f * s.t;
    s.light.shadow = .906f;
    s.light.bounce = .35f;
    s.light.travel = 1.5f;
    s.param[31] = .135f;
    s.light.dark = .041f;
    s.bloom = .146f;
    s.halation = .068f;
    s.grain = .49f;
    s.planet.stars = .46f;
    s.planet.starRoll = -s.t * .024f;
    float t = s.t;
    if (t < 37.75f) {
        float q = lin(32.16f, 37.75f, t);
        float k = ez(32.67f, 36.18f, t);
        float pitch = ez(34.47f, 37.57f, t);
        float turn = -.98f + .962f * pitch + .021f * hit(t, 37.04f, .32f) * sin(29 * (t - 37.04f));
        float fold = 1 - k;
        float off = step * 5 * cos(1.471f * fold);
        V at = V{off - .5f + 3.41f * k, 1.77f - .62f * k, -.71f * fold};
        float aperture = 3.87f + 15 * sm(32.52f, 35.93f, t) + 9.61f * sm(34.22f, 37.96f, t);
        V eye = at + ry(-.012f - 1.05f * sin(pi * q) + .59f * q) * rx(-.33f + .81f * q - .86f * pitch) * Z *
                         (aperture * (2.56f - .86f * q));
        s.cam.aim(eye, at, aperture, -.196f + .463f * sin(q * pi) + .152f * pitch);
        s.light.blade = 1.92f - 2.4f * q;
        s.earthward = norm(V{.31f, -1, .31f});
        s.solar = norm(V{-.31f + .42f * pitch, .061f + .26f * pitch, 1});
        s.cam.aperture = 11 * sm(36.02f, 33.46f, t);
        s.light.bounce = .27f;
        s.exposure = sm(32.16f, 32.87f, t) * (.94f + .2f * q);
        s.power = .42f + .57f * pitch;
        // Carry the wide camera all the way to the lower wing. The centre
        // of the same leaf is now the point of origin in the next shot.
        float dive = ez(37.011f, 37.769f, t);
        if (dive > 0) {
            float phase = (t - 37.75f) / 6.25f;
            float w = sm(37.2f, 42.23f, t);
            float yaw = mix(-.012f - 1.05f * sin(pi * q) + .59f * q, .91f - 1.11f * w, dive);
            float tilt = mix(.33f - .81f * q + .86f * pitch, 1.29f - 1.04f * w, dive);
            float roll = mix(-.196f + .463f * sin(q * pi) + .152f * pitch, .34f - .82f * w, dive) -
                         .281f * sin(pi * dive);
            turn *= 1 - dive;
            float h = expf(mix(log(aperture), -.36f + .11f * phase, dive));
            V focus = mix(at, V{17.47f + 5 * phase, 1.5f - 1.59f * phase, -.032f}, dive);
            float f = mix(2.56f - .86f * q, 1.42f + 1.05f * w, dive);
            s.cam.aim(focus + ry(yaw) * rx(-tilt) * Z * (h * f), focus, h, roll);
            s.cam.aperture = 13.f * sq(dive);
            s.light.blade = mix(s.light.blade, -2.41f + 3.87f * phase, dive);
            s.light.bounce = mix(s.light.bounce, .13f, dive);
            s.solar = norm(mix(s.solar, V{-.46f + .34f * phase, .14f, 1}, dive));
            s.exposure = mix(s.exposure, .915f, dive);
            s.space = mix(s.space, .96f, dive);
        }
        ribbon(s, 7, fold, turn, 1);
    } else if (t < 44.f) {
        float q = lin(37.75f, 44, t), dolly = ez(38.52f, 42.05f, t);
        float r = sm(37.2f, 42.23f, t);
        float h = expf(mix(-.36f, 4.592f, dolly) + .11f * q);
        float tilt = 1.29f - 1.04f * r;
        float yaw = .91f - 1.11f * r;
        float roll = .34f - .82f * r + .34f * sm(41.33f, 44, t);
        V target = V{mix(21.33f + 5 * q, -18.81f, dolly), mix(-6.44f - 1.59f * q, 0.f, dolly), -.032f};
        V eye = target + ry(yaw) * rx(-tilt) * Z * (h * (1.42f + 1.05f * r));
        s.cam.aim(eye, target, h, roll);
        s.cam.aperture = 13.f * (1 - dolly);
        s.planet.starRoll = .11f + .08f * q;
        s.light.blade = -2.41f + 3.87f * q;
        s.light.bounce = .13f;
        s.solar = norm(V{-.46f + .34f * q, .14f, 1});
        s.space = .96f;
        s.exposure = .915f;
        s.bloom = .142f;
        for (float side : {1.f, -1.f}) {
            s.push({}, side > 0 ? Rot{} : rz(pi));
            for (int m : {-1, 1}) {
                if (q < .32f && (m > 0 || side < 0)) continue;
                s.push({3.86f, m * 7.94f, 0});
                ribbon(s, m > 0 ? 13 : 2, 0, 0, q < .33f);
                s.pop();
                s.box({1.947f, m * 7.94f, 0}, {3.92f, .462f, .42f}, silver);
                s.box({3.65f, m * 7.94f, 0}, {.47f, 14.54f, .43f}, ink);
            }
            s.pop();
        }
        for (float x : {-1.f, 1.f})
            for (float y : {-1.f, 1.f}) {
                s.push(V{1.2f * x, y * 7.94f, 0});
                truss(s, {}, X * 2.34f * x, Y, .96f, 3, .101f);
                s.box({1.12f * x, 0, 0}, {1.44f, .51f, 1.11f}, graphite, .091f);
                s.pop();
            }
        s.cyl({}, .83f, 21.17f, steel, 24);
        for (int k = -5; k <= 5; k++) {
            s.cyl({0, k * 1.66f, 0}, 1.56f, 1.412f, wrap, 20, .081f);
            s.cyl({0, k * 1.66f + .51f, 0}, 1.63f, .198f, graphite, 20, .022f);
        }
        s.param[6] = sm(42.24f, 43.4f, t);
        s.power = 1 - .93f * sm(42.86f, 44, t);
        s.black = 0;
    }
}
} // namespace wing
