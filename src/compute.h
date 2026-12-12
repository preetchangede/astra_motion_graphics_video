#pragma once
#include "stage.h"
namespace engine {
constexpr Mat die = {Die, {.066f, .117f, .143f}, .141f, 1}, green = {Board, {.017f, .067f, .061f}, .235f};
constexpr Mat mica = {Black, {.04f, .052f, .076f}, .164f},
              ceramic = {Porcelain, {.056f, .059f, .069f}, .344f};
constexpr Mat palladium = {Metal, {.601f, .633f, .696f}, .237f}, moly = {Metal, {.27f, .32f, .373f}, .241f};
void frame(Stage& s, V center, V size, float w, Mat m, float bevel) {
    for (float d : {-1.f, 1.f}) {
        s.box(center + X * (d * (size.x - w) * .5f), {w, size.y, size.z - w * 2}, m, bevel);
        s.box(center + Z * (d * (size.z - w) * .5f), {size.x, size.y, w}, m, bevel);
    }
}
void package(Stage& s) {
    float t = s.t;
    float expand = ez(31.87f, 33.38f, t);
    float fall = ez(33.64f, 34.48f, t);
    float split = expand - fall;
    float lift = split * .85f + .049f * hit(t, 34.482f, .19f) * sinf((t - 34.482f) * 38);
    bool rich = t < 35.75f;
    // Logic die. The x/z scale here is 16,000 times the gate shot.
    if (t < 31.34f) {
        s.rect({}, X * .662f, Z * .548f, die);
        return;
    }
    s.push(Y * lift);
    s.box({0, -.035f, 0}, {1.324f, .069f, 1.096f}, mica, .006f);
    s.rect({}, X * .661f, Z * .547f, die);
    frame(s, {0, -.002f, 0}, {1.335f, .006f, 1.109f}, .008f, palladium, .002f);
    s.box({0, -.075f, 0}, {1.353f, .026f, 1.127f}, copper, .004f);
    s.box({0, -.094f, 0}, {1.37f, .019f, 1.14f}, graphite, .004f);
    if (t > 32.03f && t < 34.67f) {
        for (int i = -13; i <= 13; i++)
            for (int j = -11; j <= 11; j++) {
                if (abs(i) < 12 && abs(j) < 9 && ((i + j) & 1)) continue;
                s.cyl({i * .049f, -.112f, j * .048f}, .014f, .023f, brass, 7);
            }
    }
    s.pop();
    float memory = expand - ez(33.59f, 34.29f, t);
    for (int i : {-1, 1})
        for (int j : {-1, 1}) {
            float x = i * (.909f + memory * .138f);
            float z = j * (.301f + memory * .092f);
            s.push({x, -.098f + memory * (.047f + .134f * (i + .6f * j)), z});
            s.box({0, .014f, 0}, {.416f, .028f, .546f}, nickel, .005f);
            for (int k = 0; k < 6; k++) {
                float y = k * (.014f + .061f * memory) + .031f;
                s.box({0, y, 0}, {.403f, .011f, .53f}, k % 2 ? mica : graphite, .002f);
                s.box({0, y - .006f, 0}, {.407f, .002f, .534f}, k % 3 ? moly : brass);
                if (memory > .01f && k > 0) {
                    for (int a : {-1, 1})
                        for (int j = -4; j <= 4; j++) {
                            float gap = .064f * memory;
                            s.cyl({a * .172f, y - .007f - .5f * gap, j * .053f}, .009f, gap, brass, 6);
                        }
                }
            }
            float y = .116f + memory * .305f;
            s.box({0, y, 0}, {.416f, .019f, .546f}, mica, .004f);
            frame(s, {0, y + .01f, 0}, {.396f, .005f, .526f}, .006f, moly, .001f);
            for (int k = -2; k <= 2; k++)
                s.box({k * .07f, y + .011f, 0}, {.032f, .002f, .473f}, k % 2 ? mica : obsidian);
            s.pop();
        }
    // Interposer with a perimeter of individual gold connections.
    float substrate = expand - ez(33.35f, 34.10f, t);
    float pcb = expand - ez(33.21f, 33.965f, t);
    float glue = -.135f - .241f * substrate;
    s.box({0, glue, 0}, {2.312f, .065f, 1.236f}, mica, .006f);
    frame(s, {0, glue + .036f, 0}, {2.31f, .012f, 1.228f}, .026f, brass, .003f);
    s.box({0, glue - .048f, 0}, {2.33f, .03f, 1.26f}, moly, .006f);
    if (rich) {
        for (int i = -21; i <= 21; i++)
            for (int j = -10; j <= 10; j++) {
                if (abs(i) < 18 && abs(j) < 8 && (i + j) % 3) continue;
                V p = {i * .052f, glue + .044f, j * .054f};
                s.cyl(p, .016f, .02f, brass, 6);
            }
    }
    // Laminated core and BGA. The ball field has offset breakout lanes.
    float base = -.255f - .671f * pcb;
    s.push(Y * base);
    s.box({0, 0, 0}, {2.94f, .118f, 2.397f}, green, .018f);
    s.box({0, -.066f, 0}, {2.928f, .023f, 2.38f}, graphite, .007f);
    s.box({0, -.049f, 0}, {2.942f, .009f, 2.401f}, brass, .002f);
    s.box({0, .059f, 0}, {2.432f, .022f, 1.317f}, obsidian, .012f);
    frame(s, {0, .072f, 0}, {2.865f, .029f, 2.312f}, .056f, moly, .006f);
    for (int b : {-1, 1}) {
        for (int j = 0; j < 3; j++)
            for (int i = -16; i <= 16; i++) {
                V p = {.0775f * i, .098f, b * (.737f + j * .116f)};
                float w = .047f;
                if ((j * 18 + i + 43) % 11 == 0) continue;
                s.box(p, {w, .063f, .084f}, ceramic, rich ? .006f : 0);
                for (float k : {-1.f, 1.f})
                    s.box(p + Z * (k * .034f), {w + .002f, .064f, .019f}, nickel);
            }
        for (int j = -7; j <= 7; j++) {
            V p = {1.303f * b, .088f, j * .093f};
            s.box(p, {.117f, .056f, .049f}, moly, .008f);
            s.box(p + Y * .022f, {.067f, .024f, .047f}, mica, .006f);
        }
    }
    if (rich) {
        for (int i = -15; i <= 15; i++)
            for (int j = -11; j <= 11; j++) {
                if (abs(i) % 6 < 1 || abs(j) % 5 < 1) continue;
                V p = {i * .086f, -.122f, j * .088f};
                s.sphere(p, {.033f, .039f, .033f}, chrome, 7, 4);
            }
    }
    s.pop();
    // Mirror bezel descends separately from the dark ceramic package.
    float rim = expand - ez(33.43f, 34.326f, t);
    s.push(Y * (base + .182f + rim * .216f));
    frame(s, {}, {2.907f, .115f, 2.349f}, .123f, palladium, .022f);
    frame(s, Y * .054f, {2.848f, .029f, 2.285f}, .074f, steel, .012f);
    frame(s, Y * .067f, {2.84f, .009f, 2.27f}, .012f, graphite, .003f);
    for (int x : {-1, 1})
        for (int z : {-1, 1}) {
            V p = {x * 1.372f, .072f, z * 1.093f};
            s.cyl(p, .048f, .009f, graphite, 28);
            s.cyl(p + Y * .003f, .032f, .009f, palladium, 19);
            s.cyl(p + Y * .008f, .018f, .005f, obsidian, 6);
        }
    s.pop();
}
} // namespace engine
#include "card.h"
#include "fleet.h"
void Stage::compute() {
    using namespace engine;
    using lab::path;
    chapter = 4;
    if (t < 31.62f) siliconprint::atlas(device);
    float face = ez(30.5f, 32.16f, t), drop = ez(31.98f, 33.64f, t);
    float seat = ez(33.53f, 35.19f, t), card = ez(34.62f, 36.59f, t);
    float small = sm(30.5f, 31.67f, t);
    float H = expf(path(t, {{30.5f, -6.957f, .39f},
                            {30.81f, -5.862f, 6.76f},
                            {31.36f, -1.12f, 6.49f},
                            {31.76f, .52f, 1.47f},
                            {32.26f, .92f, .43f},
                            {33.58f, 1.125f, .037f},
                            {34.38f, .943f, -.19f},
                            {34.86f, 1.103f, 1.45f},
                            {35.77f, 2.042f, .59f},
                            {36.63f, 2.404f, .161f}}));
    float phase = -1.0702f - .824f * face - 1.342f * drop - .853f * seat - 1.003f * card;
    float angle = pi * .49967f - .369f * face - .934f * drop + .783f * seat + .069f * card;
    float roll = -.022f + .192f * face - .283f * drop + .173f * seat - .29f * card;
    float dist = H * (1.51f + .671f * face + .18f * drop - .21f * seat - .32f * card);
    V center = Y * (-.044f * face - .057f * drop + .052f * seat + .268f * card);
    V arm = xz(phase, cosf(angle)) + Y * sinf(angle);
    cam.aim(center + arm * dist, center, H, roll);
    cam.aperture = 6 + 11 * small + 4 * drop - 8 * seat;
    light.ambient = {.0029f, .0045f, .0064f};
    light.sky = {.027f, .049f, .067f};
    light.key = mix(frost, warm, .411f);
    light.rim = mix(warm, frost, .518f);
    light.fill = frost * .846f;
    light.low = V{.29f, .245f, .21f} + frost * (.36f * drop);
    light.intensity = .861f - .157f * seat + .063f * (drop - seat);
    light.shadow = .84f;
    light.bounce = .77f;
    light.rotate = .96f + .39f * (t - 31.47f) - .79f * seat;
    light.blade = .83f * sinf(t * 1.81f);
    light.travel = .87f * cosf(t * 1.7f);
    light.dark = .061f + .04f * drop;
    ao = 1.34f;
    grain = .72f;
    vignette = .58f;
    contrast = 1.085f;
    exposure = .759f + .07f * small;
    bloom = .124f + .046f * small;
    halation = .078f - .038f * small;
    if (t < 38.21f) {
        engine::package(*this);
        circuitry(*this);
        cooler(*this);
    }
    fleet(*this);
}
