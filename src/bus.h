#pragma once
#include "hardware.h"
#include "radiant.h"
// A removable eight-bay barrel. All dimensions in metres. In close-up the
// three front cassettes have their own timing, fasteners and status strips.
namespace bus {
constexpr Mat offwhite{Porcelain, {.53f, .56f, .57f}, .36f}, woven{Black, {.119f, .158f, .223f}, .36f},
    blanket{Foil, {.85f, .413f, .094f}, .31f};
constexpr int count = 8;
constexpr float pitchAngle = tau / count;
inline float lock(float t, float a, float b) {
    return ez(a, b, t) + .022f * hit(t, b - .06f, .095f) * sinf(38 * (t - b + .06f));
}
inline void flange(Stage& s, float y, float r, int level) {
    int n = level ? 88 : 24;
    s.band({}, r - .23f, y - .066f, r - .23f, y + .065f, slate, n);
    s.band({}, r - .23f, y - .065f, r, y - .065f, steel, n);
    s.band({}, r, y - .065f, r, y + .065f, nickel, n);
    s.band({}, r, y + .065f, r - .23f, y + .065f, chrome, n);
    if (level) {
        s.band({}, r + .001f, y - .019f, r + .001f, y + .019f, ink, n);
        for (int i = 0; i < 24; i++) {
            V a = xz(tau * i / 24, r - .105f);
            s.cyl(a + Y * (y + .037f), .053f, .093f, i % 6 ? ink : brass, 6);
        }
    }
}
// A small cutaway. The load lifts on three staggered detents. Keep the centre
// of the middle optical telltale fixed in door coordinates as the camera lands.
inline float seat(float t, int j) {
    float start = 95.71f + .177f * (j + 1);
    return 1 - lock(t, start, start + .996f);
}
inline void spares(Stage& s, float t) {
    s.box({0, 0, .113f}, {1.16f, 1.431f, .163f}, ink, .028f);
    for (float d : {1, -1}) {
        s.box({d * .528f, 0, .194f}, {.128f, 1.431f, .191f}, steel, .018f);
        s.box({d * .516f, 0, .289f}, {.028f, 1.421f, .031f}, copper, .009f);
        s.box({0, d * .601f, .198f}, {.947f, .198f, .172f}, slate, .016f);
        s.box({0, d * .598f, .282f}, {.714f, .131f, .039f}, blanket, .009f);
        for (int q = -2; q <= 2; q++) {
            s.push({d * .556f, q * .321f, .291f}, rx(pi / 2));
            nut(s, {}, .027f, ink, 8);
            s.pop();
        }
    }
    for (int j = -1; j <= 1; j++) {
        float y = .34f * j;
        float pos = seat(t, j);
        for (float d : {1, -1}) {
            float a = .403f * d;
            V base{a, y, .178f};
            s.link(base, base + Z * (.073f + pos * .411f), .024f, steel);
            s.box({0, y + d * .165f, .213f}, {.91f, .039f, .102f}, nickel, .006f);
        }
        s.box({0, y, .208f}, {.705f, .222f, .041f}, pitch, .006f);
        for (int q = -12; q <= 12; q++)
            s.box({q * .026f, y, .229f}, {.018f, .16f, .031f}, electrum);
        s.push({0, y, .247f + pos * (.753f + .116f * j)}, ry(.057f * pos));
        s.box({0, 0, .064f}, {.894f, .311f, .136f}, blueiron, .021f);
        s.box({0, 0, .11f}, {.865f, .285f, .064f}, nickel, .012f);
        s.box({0, 0, .13f}, {.775f, .257f, .079f}, graphite, .017f);
        s.box({0, 0, .151f}, {.724f, .228f, .064f}, ink, .009f);
        for (float d : {1, -1}) {
            s.box({d * .402f, 0, .141f}, {.051f, .231f, .071f}, electrum, .012f);
            s.push({d * .401f, 0, .183f}, rx(pi * .5f));
            nut(s, {}, .021f, graphite);
            s.pop();
            for (int h = 0; h < 8; h++) {
                s.box({d * (.146f + .027f * h), 0, .185f}, {.016f, .176f, .017f}, h % 3 ? pitch : steel,
                      .003f);
            }
            for (int k = -6; k <= 6; k++) {
                s.box({k * .055f, d * .147f, .065f}, {.043f, .019f, .076f}, k % 3 ? copper : graphite);
            }
        }
        s.box({0, 0, .183f}, {.262f, .207f, .036f}, steel, .005f);
        s.box({0, 0, .201f}, {.239f, .187f, .018f}, pitch, .005f);
        s.box({0, 0, .212f}, {.201f, .154f, .019f}, woven, .005f);
        s.box({0, 0, .224f}, {.163f, .124f, .011f}, ink, .003f);
        float key = t - (96.699f + .177f * (j + 1));
        float light = sm(-.05f, .04f, key) + 2.4f * hit(key, 0, .089f);
        float field = gl((key - .056f) * 8);
        for (float d : {1, -1})
            s.box({d * .085f, 0, .228f}, {.006f, .123f, .007f}, glow(arc * (.124f + 2 * field)));
        V glowColor = mix(V{.048f, .073f, .092f}, spark, sm(.0f, .18f, key)) * max(.25f, light);
        s.box({0, 0, .231f}, {.018f, .076f, .007f}, glow(glowColor), .001f);
        s.pop();
    }
}
// Outward-facing, keyed doors with alternately machined and wrapped skins.
inline void tile(Stage& s, int i, int k, float pull, float y, float t, bool close) {
    float base = pitchAngle * i;
    Rot roll = ry(base);
    float dz = 1.48f + pull * (2.74f + .482f * (k % 2));
    s.push(roll * Z * dz + Y * y, roll * ry(pull * .155f));
    if (i == 1 && k == 2 && close && t >= 95.5f) {
        spares(s, t);
        s.pop();
        return;
    }
    bool type = (i + 3 * k) % 3;
    Mat metal = type ? (k % 2 ? nickel : offwhite) : (k == 1 || k == 2 ? blanket : wrap);
    s.box({0, 0, .017f}, {1.194f, 1.458f, .105f}, ink, .026f);
    s.box({0, 0, .081f}, {1.161f, 1.392f, .102f}, metal, .038f);
    s.box({.056f, .334f, .138f}, {.961f, .607f, .047f}, type ? slate : wrap, .019f);
    s.box({-.366f, -.352f, .148f}, {.32f, .644f, .073f}, type ? blanket : nickel, .018f);
    if (type) {
        for (int j = 0; j < 8; j++) {
            s.box({.049f, .113f + .061f * j, .173f}, {.811f, .021f, .063f}, j % 2 ? steel : ink);
        }
    }
    s.box({.18f, -.355f, .135f}, {.618f, .637f, .075f}, graphite, .031f);
    s.box({.189f, -.365f, .185f}, {.547f, .499f, .043f}, type ? ink : offwhite, .016f);
    s.box({.152f, -.315f, .211f}, {.277f, .241f, .031f}, blueiron, .007f);
    s.box({.148f, -.31f, .229f}, {.211f, .172f, .01f}, type ? wrap : electrum);
    if (i % 2 == 0) {
        s.box({.177f, -.555f, .21f}, {.48f, .067f, .06f}, ink, .01f);
        for (int j = -1; j <= 1; j++) {
            float a = sm(94.86f, 95.26f, t - abs(k - 1) * .08f - j * .028f);
            s.box({.155f + .13f * j, -.55f, .242f}, {.084f, .023f, .017f},
                  glow(mix(arc, vanilla, float(j == 0)) * (a * 1.21f + .043f)));
        }
    }
    if (close) {
        for (int a : {1, -1}) {
            s.box({a * .551f, 0, .136f}, {.04f, 1.378f, .035f}, steel);
            for (float b : {-.64f, -.032f, .63f}) {
                s.push({a * .548f, b, .152f}, rx(pi * .5f));
                nut(s, {}, .033f, ink, 10);
                s.pop();
            }
        }
        s.link({-.417f, -.53f, .264f}, {-.417f, -.138f, .264f}, .027f, nickel, 8);
        s.box({-.419f, -.135f, .187f}, {.118f, .081f, .195f}, ink, .017f);
        s.box({-.419f, -.53f, .187f}, {.118f, .081f, .195f}, ink, .017f);
        s.box({.503f, 0, .161f}, {.011f, 1.36f, .055f}, electrum);
    }
    s.pop();
}
inline void cap(Stage& s, int dir, float expansion, int level) {
    float t = s.t;
    s.push({0, dir * (3.491f + expansion * 4.81f), 0}, (dir < 0 ? rx(pi) : Rot{}) * ry(expansion * .652f));
    int n = level ? 88 : 24;
    s.cyl({}, 1.66f, .23f, nickel, n, .021f);
    s.cyl(Y * .195f, 1.593f, .19f, ink, n, .01f);
    s.cyl(Y * .574f, 1.47f, .617f, blanket, 16, .067f);
    s.cyl(Y * .84f, 1.522f, .085f, chrome, n);
    s.cyl(Y * .914f, 1.451f, .116f, ink, n);
    s.cyl(Y * .996f, 1.063f, .12f, offwhite, n, .027f);
    s.cyl(Y * 1.069f, .882f, .096f, graphite, n, .019f);
    s.cyl(Y * 1.116f, .621f, .056f, firegold, n, .012f);
    s.cyl(Y * 1.143f, .564f, .042f, pitch, n);
    if (level) {
        for (int i = 0; i < 24; i++) {
            float a = tau * (i + .5f) / 24;
            s.push({}, ry(a));
            s.box({0, .548f, 1.477f}, {.052f, .576f, .053f}, electrum);
            if (i % 3 == 0) {
                s.box({0, .503f, 1.49f}, {.325f, .458f, .101f}, ink, .017f);
                s.box({0, .467f, 1.551f}, {.26f, .223f, .057f}, slate);
                s.box({0, .593f, 1.565f}, {.187f, .033f, .021f},
                      glow(apricot * (.45f + 1.52f * gl((t - 90.65f - .019f * i) * 16))));
            }
            s.box({0, .989f, 1.29f}, {.075f, .16f, .252f}, i % 2 ? steel : ink, .009f);
            nut(s, {0, 1.07f, 1.317f}, .043f);
            s.pop();
        }
        s.cyl(Y * 1.161f, .39f, .067f, nickel, n, .011f);
        s.cyl(Y * 1.188f, .32f, .064f, ink, n);
        s.cyl(Y * 1.218f, .167f, .022f, slate, n);
    }
    s.pop();
}
inline void barrel(Stage& s, int level = 0) {
    float t = s.t;
    float uncage = ez(90.64f, 92.97f, t);
    float clasp = lock(t, 93.55f, 95.23f);
    float spread = uncage - clasp;
    float split = ez(91.39f, 93.235f, t) - lock(t, 93.58f, 94.834f);
    int n = level ? 68 : 20;
    for (int dir : {-1, 1})
        cap(s, dir, spread, level);
    s.cyl({}, .635f, 6.95f + 7.79f * spread, steel, n);
    for (int y = 0; y < 5; y++) {
        float axis = (y - 2) * (1.649f + 1.87f * spread);
        flange(s, axis, 1.664f, level);
        s.cyl(Y * axis, 1.384f, .159f, graphite, n);
        s.cyl(Y * axis, .911f, .257f, blanket, n);
        if (level)
            for (int j = 0; j < 12; j++)
                s.link(xz(j * tau / 12, .81f) + Y * (axis - .24f),
                       xz(j * tau / 12, .81f) + Y * (axis + .24f), .04f, copper, 7);
    }
    for (int k = 0; k < 4; k++) {
        float y = (k - 1.5f) * (1.649f + 1.87f * spread);
        s.push(Y * y, ry(-spread * .37f * (k - 1.5f)));
        s.cyl({}, 1.288f, 1.41f, k % 2 ? ink : wrap, 16);
        for (int i = 0; i < count; i++) {
            float az = (i + .5f) * pitchAngle;
            s.push({}, ry(az));
            s.box(Z * 1.461f, {.071f, 1.48f, .18f}, steel);
            s.link({.087f, -.736f, 1.422f}, {.087f, .736f, 1.422f}, .041f, brass);
            if (level) {
                for (int j = -3; j <= 3; j++) {
                    s.push(Y * (.181f * j), ry(-pitchAngle * .5f));
                    s.box(Z * 1.268f, {.91f, .123f, .298f}, j == 0 ? blueiron : graphite, .018f);
                    s.box(Z * 1.416f, {.78f, .022f, .026f}, j == 0 ? glow(vanilla * .845f) : electrum);
                    s.pop();
                }
            }
            s.pop();
        }
        s.pop();
        for (int i = 0; i < count; i++) {
            s.push({}, ry((.41f - .24f * k) * spread));
            if (level)
                tile(s, i, k, split, y, t, true);
            else {
                s.push(Y * y, ry(i * pitchAngle));
                s.box(Z * 1.57f, {1.18f, 1.41f, .181f}, (i + k) % 3 == 0 ? wrap : offwhite);
                s.box({0, .13f, 1.672f}, {.92f, .722f, .085f}, i % 2 ? graphite : slate);
                s.box({0, -.405f, 1.672f}, {.73f, .169f, .102f}, firegold);
                s.pop();
            }
            s.pop();
        }
    }
    for (int i = 0; i < 8; i++) {
        float release = ez(90.05f, 92.44f, t) - lock(t, 94.52f, 95.44f);
        s.push({}, ry((i + .5f) * pitchAngle - release * .161f));
        float pos = 1.815f + 4.31f * release;
        float height = 3.43f + .18f * release;
        s.link({0, -height, pos}, {0, height, pos}, .081f, steel, 10);
        s.link({.105f, -height, pos}, {.105f, height, pos}, .036f, firegold, 8);
        for (int j = -3; j <= 3; j++) {
            float y = height * j * .311f;
            s.box({.041f, y, pos}, {.301f, .122f, .166f}, j % 2 ? graphite : nickel, .012f);
        }
        if (i % 2 == 0 && level) {
            for (int j = 0; j < 3; j++) {
                float x = j * .062f - .148f;
                hose(s, {x, -height, pos - .131f}, {x - .14f, -height - .44f, pos + .41f},
                     {x - .14f, height + .44f, pos + .41f}, {x, height, pos - .131f}, .031f,
                     j == 1 ? brass : woven, 17, 6);
            }
        }
        s.pop();
    }
}
inline void surface(Stage& s) {
    float t = s.t;
    float r = lin(89.f, 95.54f, t);
    float axis = ez(89.16f, 92.23f, t);
    float shrink = ez(91.47f, 93.15f, t);
    float dive = ez(93.565f, 95.78f, t);
    float yaw = -1.32f + .59f * r + 1.12f * axis + 1.21f * shrink - .91f * dive;
    float tilt = .079f - .535f * axis + .802f * shrink + .332f * dive;
    float h = expf(2.502f - .146f * axis + .51f * shrink - 1.264f * dive +
                   .316f * wave(90.36f, 91.52f, 92.19f, 93.3f, t) +
                   .228f * wave(93.96f, 94.65f, 94.85f, 95.4f, t));
    V at{1.011f * dive, -.31f * axis + .915f * dive, .811f * dive};
    V pos = at + ry(yaw) * rx(-tilt) * Z * (h * (2.81f - 1.211f * axis + .35f * shrink - .81f * dive));
    s.cam.aim(pos, at, h, .985f * axis + .146f * r + .182f * shrink + .219f * dive);
    s.cam.aperture = 6.2f * dive;
    s.exposure = 1.04f;
    s.space = .04f;
    s.light.rotate = .51f - 1.77f * r;
    s.light.blade = -.74f + 1.97f * r;
    s.light.ambient = {.002f, .002f, .004f};
    s.light.sky = {.008f, .013f, .024f};
    s.light.key = {1, .973f, .841f};
    s.light.rim = {1.11f, .568f, .191f};
    s.light.fill = {.425f, .61f, 1};
    s.light.dark = .044f;
    s.light.shadow = .896f;
    s.light.bounce = .29f;
    s.light.intensity = .63f + .27f * axis;
    s.solar = norm(V{-.716f, .626f, .397f});
    s.bloom = .137f;
    s.halation = .053f;
    s.grain = .37f;
    if (t < 95.5f)
        barrel(s, 1);
    else {
        // Match on the pair of long outer runners, 37 degrees off-axis.
        float q = lin(95.5f, 98.635f, t);
        float arcIn = ez(95.28f, 97.819f, t), rush = ez(97.312f, 98.839f, t);
        V aim{.063f - .063f * arcIn, .082f * (1 - arcIn), .478f + .474f * seat(t, 0)};
        float az = -.911f + .524f * arcIn + .387f * rush;
        float el = .318f - .431f * arcIn + .083f * sin(q * tau) + .113f * rush;
        float ht = expf(.385f - .07f * arcIn - 2.96f * rush);
        V eye = aim + ry(az) * rx(-el) * Z * (ht * (1.25f + .43f * q));
        s.cam.aim(eye, aim, ht, 1.225f - 1.334f * arcIn + .109f * rush);
        s.cam.aperture = 11 + 4.71f * sin(pi * q);
        s.light.rotate = -.731f + 1.238f * q;
        s.light.blade = .569f - .921f * q;
        s.light.bounce = .23f;
        s.param[31] = 3.46f;
        s.light.travel = 1.11f - .83f * q;
        s.light.intensity = .786f;
        s.bloom = .133f;
        s.box({0, 0, -.33f}, {14, 12, .514f}, ink);
        s.box({-2.16f, 0, .094f}, {.33f, 4.999f, .29f}, ink, .057f);
        truss(s, {-2.21f, -2.5f, .25f}, Y * 5.f, X, .26f, 19, .026f, steel);
        for (int i = 0; i < 4; i++)
            s.link({-2.451f - i * .076f, -3, .19f}, {-2.451f - i * .076f, 3, .19f}, .033f,
                   i % 2 ? steel : firegold, 8);
        for (int r = 0; r < 16; r++) {
            float x = -1.926f - .092f * r;
            s.link({x, -2.f, .008f}, {x, 2.f, .008f}, .034f, r % 3 ? ink : steel, 8);
        }
        for (int j = -3; j <= 3; j++) {
            float y = j * .143f;
            hose(s, {-.741f, y, .278f}, {-.98f, y - .026f, .619f}, {-1.292f, y - .014f, .622f},
                 {-1.924f, y, .231f}, .037f, j % 2 ? woven : ink);
        }
        s.box({-1.958f, 0, .19f}, {.201f, 1.502f, .228f}, nickel, .02f);
        s.box({0, 0, -.117f}, {1.32f, 1.532f, .39f}, woven, .041f);
        for (int j = -2; j <= 2; j++)
            for (int k = -1; k <= 1; k++) {
                if (j == 0 && k == 0) continue;
                s.push({j * 1.304f, k * 1.665f, -1.41f});
                tile(s, 0, abs(k + j), 0, 0, t, true);
                s.pop();
            }
        for (float d : {-1, 1}) {
            s.link({d * .672f, -2.51f, .303f}, {d * .672f, 2.51f, .303f}, .059f, steel, 20);
            s.link({d * .764f, -2.51f, .304f}, {d * .764f, 2.51f, .304f}, .029f, firegold, 12);
            s.box({0, d * .813f, .119f}, {1.27f, .138f, .22f}, nickel, .018f);
            s.box({0, d * .811f, .22f}, {1.22f, .021f, .07f}, ink, .004f);
            for (int k = -3; k <= 3; k++)
                s.box({d * .715f, k * .691f, .315f}, {.224f, .057f, .171f}, graphite, .009f);
        }
        spares(s, t);
    }
}
inline void curtain(Plate& p, const Stage& s) {
    float t = s.t;
    if (t > 95.5f) {
        for (int j = -1; j <= 1; j++) {
            V a = p.project(s.cam, {0, j * .34f, .481f + seat(t, j) * (.753f + .116f * j)});
            float t0 = 96.699f + .177f * (j + 1);
            pin(p, a, 2.36f, hit(t, t0, .124f) * 2.1f, spark, .22f);
        }
    }
    if (t < 89.72f) {
        for (int j = 0; j < p.h; j++) {
            float v = (.5f - j / float(p.h));
            float k = sm(88.94f, 89.397f, t - .64f * v);
            for (int i = 0; i < p.w; i++)
                p.at(i, j) *= k;
        }
        Plate mus(p.w, p.h);
        radiant::radiation(mus, s);
        for (int j = 0; j < p.h; j++) {
            float v = (.5f - j / float(p.h));
            float k = sm(89.38f, 88.996f, t - .57f * v);
            for (int i = 0; i < p.w; i++)
                p.at(i, j) += mus.at(i, j) * k;
        }
    }
}
} // namespace bus
