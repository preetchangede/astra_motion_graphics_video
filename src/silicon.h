#pragma once
#include "stage.h"
namespace foundry {
constexpr float radius = .68f, originY = 1.53f, slice = .092f, shaft = 13 * slice;
constexpr int slices = 26;
// Parameterize by polar distance. Cooling material drags an angular wake
// behind the seed and throws out two distinct families of capillary waves.
void pool(Stage& s, float top, float r, float extent) {
    int spokes = 244, rings = 106;
    float t = s.t;
    float ripple = sm(7.81f, 9.32f, t) * sm(13.1f, 11.4f, t);
    float meniscus = r * sm(12.84f, 12.31f, t);
    float swirl = 2.53f * t;
    auto sample = [&](float a, float u) {
        float x = u * cosf(a), z = u * sinf(a);
        float delta = u - meniscus;
        float ra = a - 1.74f * u + swirl * .35f;
        float m = sin(ra * 5 + .26f * sin(a * 9 + u * 16 + swirl)) + .42f * cos(3 * ra + 1.71f * swirl);
        float n = sin(a * 12 + u * 13 + 4 * t) + sin(a * 9 - u * 16 + 7 * t);
        float hump = .119f * gl(delta * 6) * sm(.001f, .47f, meniscus);
        float w1 = .031f * sin(12 * delta - 6 * t + m * 1.24f) * g(delta * .843f);
        float w2 = .012f * sin(27 * u - 11 * t + m + .45f * n) * g(delta * .54f);
        float d = .016f * m + .01f * n + w1 + w2;
        float y = top + hump + d * (ripple * .51f + .49f) * sm(0, .17f, u) * sm(extent, extent * .91f, u);
        return V{x, y, z};
    };
    s.param[7] = meniscus;
    U base = s.vertices.size();
    for (int j = 0; j <= rings; j++) {
        float u = float(j) / rings;
        u = extent * (.36f * u + .64f * u * u);
        for (int i = 0; i <= spokes; i++) {
            float a = tau * i / spokes;
            V p = sample(a, u);
            V v = sample(a, u + .003f) - p, b = sample(a + .002f, u) - p;
            V normal = u < 1e-5f ? Y : norm(cross(b, v));
            s.vert(p, normal);
            if (i && j) {
                U k = base + j * (spokes + 1) + i;
                s.quad(k, k - 1, k - spokes - 2, k - spokes - 1, {Liquid, {.83f, .56f, .39f}, .134f});
            }
        }
    }
    s.band({}, extent, top, extent * .96f, top - .05f, {Liquid, {.62f, .39f, .19f}, .23f}, spokes);
}
void shoulder(Stage& s, Mat metal) {
    const int n = 188;
    float profile[][2] = {{radius, 0},   {.678f, .046f}, {.668f, .079f}, {.628f, .126f},
                          {.23f, .39f},  {.119f, .485f}, {.092f, .532f}, {.088f, .631f},
                          {.081f, .65f}, {.017f, .65f},  {.0f, .648f}};
    for (size_t i = 1; i < size(profile); i++)
        s.band({}, profile[i - 1][0], profile[i - 1][1], profile[i][0], profile[i][1], metal, n);
    s.band({}, radius, 0, 0, 0, chrome, n);
}
inline float cutTime(int i) {
    return 13.58f + .031f * i + .0009f * sq(25.f - i) * .61f - .341f + .46f * sm(0, 26, i);
}
} // namespace foundry
void Stage::silicon() {
    using namespace foundry;
    if (t < 9.69f) sand();
    float a = ez(7.8f, 9.65f, t), lift = sm(9.8f, 13.12f, t);
    if (t >= 9.69f) chapter = 2;
    float transition = ez(12.02f, 14.52f, t);
    float clean = sm(11.2f, 13.5f, t);
    float reel = ez(13.39f, 15.86f, t);
    float hero = ez(15.25f, 17.84f, t);
    float inspect = ez(17.9f, 20.19f, t);
    float tip = -2.12f + (originY + 2.12f) * lift;
    // Light is gradually removed from the melt and transferred to three
    // narrow studio reflections, leaving the crystal cold and mirrorlike.
    exposure = mix(exposure, .67f + .225f * clean, a);
    contrast = mix(contrast, 1.07f, a);
    grain = .71f;
    bloom = mix(bloom, .18f - .052f * clean, a);
    halation = mix(halation, .126f - .077f * clean, a);
    param[6] = sm(7.83f, 9.24f, t) * sm(13.27f, 11.91f, t);
    param[8] = sm(9.2f, 10.7f, t) * sm(12.86f, 11.53f, t);
    param[9] = clean;
    param[10] = sm(17.77f, 19.28f, t);
    param[11] = hero;
    if (chapter == 2) param[0] = param[6];
    light.ambient = mix(light.ambient, {.0029f, .0043f, .0064f}, a);
    light.sky = mix(light.sky, {.025f, .044f, .062f}, a);
    light.rotate = mix(light.rotate, .35f - .32f * (t - 9) + 1.32f * reel + .42f * inspect, a);
    light.travel = mix(light.travel, -.73f + 1.23f * sinf(t * 1.34f), a);
    light.key = mix(light.key, mix(warm, frost, .26f + .4f * clean), a);
    light.fill = mix(light.fill, mix(warm, frost, .62f) * 1.08f, a);
    light.rim = mix(light.rim, mix(honey * 1.32f, warm * .94f, clean), a);
    light.blade = mix(light.blade, .69f * cosf((t - 9) * 1.45f) + .28f, a);
    light.low = mix(light.low, mix(ember * 2.12f, frost * .128f, clean), a);
    vignette = .52f;
    light.bounce = .73f;
    light.intensity = 1 - .46f * sm(19.69f, 21.12f, t);
    light.shadow = .59f;
    V mid = {.037f, .0f, 0};
    float dist = 4.64f + mineral::shatter(t) * .24f;
    float drop = ez(6.67f, 9.85f, t);
    float orbitAngle = .132f + .13f * sin(t * .58f) + drop * .81f;
    float oldHeight = 2.44f + mineral::shatter(t) * .22f + drop * 1.8f;
    float arc = ez(8.85f, 10.67f, t);
    float top = interp(t, {{7.8f, -1.12f}, {9.22f, 0}, {12.13f, 0}, {13.31f, -1.6f}});
    if (t < 13.26f) {
        float exposed = tip + shaft + .65f;
        float wet = sm(.01f, .648f, exposed - top);
        float poolR = sm(7.84f, 9.65f, t) * (2.5f + sm(8.8f, 10.21f, t) * 2.1f);
        if (poolR > .003f) pool(*this, top, radius * wet, poolR);
    }
    float close = ez(9.84f, 11.32f, t);
    float tall = ez(11.21f, 13.04f, t);
    float eyeAngle =
        mix(orbitAngle, 1.017f - .887f * arc - .18f * tall + .209f * transition + .07f * hero, a);
    float h = mix(oldHeight,
                  3.69f - 1.91f * arc + .42f * close + 2.04f * tall - 1.3f * transition + .31f * reel -
                      1.43f * hero,
                  a);
    V look = mix(mid, Y * (.176f * arc + .713f * close + .641f * tall), a);
    look.x += -.31f * close + .31f * tall + .083f * reel - .083f * hero;
    float roll =
        mix(.096f - .219f * drop,
            -.277f + .33f * arc - .18f * close + .19f * tall - .073f * transition - .035f * hero, a);
    dist = mix(dist, 5.16f + 1.75f * tall + .54f * transition - 2.93f * hero, a);
    float dive = lin(19.42f, 21.5f, t);
    V plane = Y * originY;
    // The overhead camera descends on the same individual street that
    // will become a navigable chasm between routing layers.
    float oblique = sm(17.43f, 19.52f, t);
    if (t >= 17.41f) {
        float upright = ez(19.31f, 21.57f, t);
        h *= expf(-.50f * oblique - 4.52f * powf(dive, 1.66f));
        h *= 1 - .066f * sm(17.67f, 18.61f, t);
        dist *= expf(-.95f * oblique - 4.6f * powf(dive, 1.66f));
        eyeAngle = mix(eyeAngle, .311f, oblique);
        eyeAngle = mix(eyeAngle, pi * .4997f, upright);
        look = plane + V{-.152f, .003f, -.142f} * (oblique * (1 - upright));
        look.x += .123f * wave(18.1f, 19.3f, 19.7f, 21, t);
        look += Y * .00245f * upright;
        roll += .26f * oblique - .14f * upright;
    }
    V eye = look + V{0, dist * sinf(eyeAngle), dist * cosf(eyeAngle)};
    cam.aim(eye, look, h, roll);
    cam.aperture = mix(63.f, 24.f + 5 * arc - 6 * transition + 15 * hero, a);
    cam.focus = dist + mix(.27f, -.073f - .48f * close + .39f * transition + .16f * hero, a);
    cam.focus = mix(cam.focus, dist, oblique);
    if (t < 9.69f) return;
    V hub = Y * tip;
    float tilt = -1.18f * transition - .23f * reel;
    float turn = -.17f * (1 - transition) + .29f * transition + .08f * reel;
    Rot orientation = rz(tilt) * rx(turn);
    Mat ingot = {Boule, {.29f, .34f, .397f}, .152f, 0};
    float seedAway = ez(13.36f, 14.56f, t);
    if (t < 14.56f) {
        push(hub, orientation * ry(t * .67f));
        push(Y * (shaft + seedAway * 5.8f));
        shoulder(*this, ingot);
        pop();
        pop();
    }
    for (int i = 0; i < slices; i++) {
        float u = i / float(slices - 1);
        float when = cutTime(i);
        float cut = sm(when - .031f, when + .154f, t);
        float freed = ez(when - .065f, when + .514f, t);
        float fan = sm(13.64f + .61f * u, 15.72f + .34f * u, t);
        float fall = ez(15.63f - .24f * u, 17.18f - .43f * u, t);
        float select = i ? 0 : hero;
        float y = shaft - (i + .5f) * slice;
        float spacing = 1 + .767f * fan;
        V p = hub + orientation * Y * (y * spacing + .173f * freed);
        p += V{0, .39f * sin(u * pi), -.59f * sin(u * pi)} * fan;
        if (i > 0) {
            p += V{-6.4f - 2.f * u, -2.27f * u, -1.8f} * fall;
            if (fall > .996f) continue;
        }
        p = mix(p, plane, select);
        float zangle = tilt + fan * (.194f + .375f * (1 - u));
        float xangle = turn + fan * (.32f - .44f * u);
        float spin = .67f * t + .093f * fan * i;
        if (i == 0) {
            zangle = mix(zangle, -.412f + .412f * inspect, select);
            xangle = mix(xangle, 1.042f * (1 - inspect), select);
            spin = mix(spin, 10.85f + 1.11f * sm(15.38f, 20.89f, t) + .607f * inspect, select);
            spin = mix(spin, 4 * pi, ez(20.35f, 21.5f, t));
        }
        float thick = mix(slice + .00012f, .0081f - .0032f * select, freed);
        Mat side = ingot;
        side.a = y;
        side.b = cut;
        Mat wafer = {Wafer, {.17f, .209f, .238f}, .086f, float(i), freed};
        push(p, rz(zangle) * rx(xangle) * ry(spin));
        int n = i == 0 ? 392 : 154;
        float bevel = (.0016f + .0005f * fan) * cut;
        float r = radius;
        band({}, r, -thick * .5f + bevel, r, thick * .5f - bevel, side, n);
        float laser = g((when - t + .025f) * 28) * sm(13.47f, 13.61f, t);
        if (cut > 0 || laser > .01f) {
            Mat edge = {Cut, {.78f, .84f, .87f}, .077f, laser};
            band({}, r, thick * .5f - bevel, r - bevel - .0002f, thick * .5f, edge, n);
            band({}, r, -thick * .5f + bevel, r - bevel - .0002f, -thick * .5f, edge, n);
            band({}, r - bevel - .0002f, thick * .5f, 0, thick * .5f, wafer, n);
            band({}, r - bevel - .0002f, -thick * .5f, 0, -thick * .5f, wafer, n);
            if (laser > .025f) {
                band({}, r + .00032f, thick * .5f - .0133f, r + .00032f, thick * .5f,
                     glow(mix(warm, honey, .72f) * (24 * laser)), n);
            }
        } else if (i == 0 || i == slices - 1) {
            band({}, radius, (i ? -1 : 1) * thick * .5f, 0, (i ? -1 : 1) * thick * .5f, ingot, n);
        }
        pop();
    }
}
