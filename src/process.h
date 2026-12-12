#pragma once
#include "stage.h"
namespace lab {
// Hermite paths use velocities in world units per second. The transfer
// between successive levels keeps the same velocity at each boundary.
struct Key {
    float t, p, v;
};
inline float path(float t, initializer_list<Key> keys) {
    auto a = *keys.begin();
    for (auto b : keys) {
        if (t <= a.t) return a.p;
        if (t < b.t) {
            float dt = b.t - a.t, x = (t - a.t) / dt;
            return mix(a.p, b.p, st(x)) + dt * x * (1 - x) * ((1 - x) * a.v - x * b.v);
        }
        a = b;
    }
    return a.p;
}
constexpr Mat dielectric = {Black, {.029f, .089f, .125f}, .23f},
              tungsten = {Metal, {.49f, .52f, .58f}, .218f};
constexpr Mat rose = {Metal, {.715f, .334f, .176f}, .242f}, cold = {Black, {.037f, .045f, .068f}, .28f};
constexpr float pitch = 1.89f, period = 1.63f;
void roof(Stage& s) {
    float t = s.t;
    if (t > 22.11f) return;
    // Physical split along the scribe street. A unit is now 1/1000 of
    // the same unit in the oblique view of the wafer.
    float gap = 4.72f * ez(21.562f, 22.088f, t);
    for (float dir : {-1.f, 1.f}) {
        float l = dir * gap, r = l + dir * 18;
        U k = s.vertices.size();
        s.vert({l, 23, -16}, Y, {0, 0, -.016f});
        s.vert({l, 23, 16}, Y, {0, 0, .016f});
        s.vert({r, 23, 16}, Y, {dir * .018f, 0, .016f});
        s.vert({r, 23, -16}, Y, {dir * .018f, 0, -.016f});
        s.quad(k, k + 1, k + 2, k + 3, {Wafer, {.19f, .22f, .29f}, .13f, 0, 1});
        s.box({(l + r) / 2, 22.41f, 0}, {18, 1.178f, 32}, obsidian, .035f);
        for (int i = 0; i < 6; i++) {
            float p = l - dir * (.017f + .04f * (i % 2));
            s.box({p, 22.91f - i * .191f, 0}, {.13f, .073f, 32},
                  i == 1 ? glow(honey * 3.27f) : (i % 2 ? graphite : copper), .014f);
        }
        for (int i = -22; i < 23; i++)
            s.box({l - dir * .094f, 22.32f, i * .58f}, {.097f, .59f, .29f}, nickel, .022f);
    }
}
void levels(Stage& s) {
    float t = s.t;
    constexpr float heights[] = {17.4f, 12.1f, 7.4f, 4.36f};
    constexpr float cues[] = {22.31f, 22.61f, 22.90f, 23.13f};
    for (int layer = 0; layer < 4; layer++) {
        float plane = heights[layer], cue = cues[layer];
        if (s.cam.eye.y < plane - 2.2f) continue;
        float f = 1 - .126f * layer;
        float open = ez(cue - .46f, cue + .07f, t);
        float span = (.56f + open * 3.28f) * f;
        s.push(Y * plane, ry((layer % 2 == 0 ? pi * .5f : 0.f) + .06f * layer), f);
        RNG rng{U(1374 + layer * 149)};
        for (float dir : {-1.f, 1.f}) {
            for (int i = -12; i <= 12; i++) {
                float z = i * 1.04f, x = dir * (span + .44f * rng.f() + .29f * ::tri(.15f * i));
                float h = rng.range(.57f, .91f), l = 13.f - abs(x), mid = x + dir * l * .5f;
                Mat m =
                    (i + layer) % 3 == 0 ? steel : (layer == 1 ? tungsten : (layer == 2 ? oxide : rose));
                s.box({mid, 0, z}, {l, h, .78f}, m, .063f);
                s.box({mid, -h * .5f + .008f, z}, {l, .107f, .827f}, graphite, .019f);
                s.box({mid, h * .5f - .012f, z}, {l, .041f, .51f}, i % 3 ? copper : nickel, .008f);
                s.box({x - dir * .013f, 0, z}, {.05f, .29f, .49f}, obsidian, .02f);
                s.box({x - dir * .046f, 0, z}, {.044f, .074f, .415f},
                      glow(mix(honey, frost, layer / 3.f) * (1.16f + 3 * open)), .01f);
                if (i % 3) {
                    V p = {x + dir * .63f, h * .5f, z};
                    s.cyl(p, .261f, .175f, obsidian, 19, .023f);
                    s.cyl(p + Y * .48f, .172f, .86f, chrome, 19, .014f);
                    s.cyl(p + Y * .94f, .243f, .102f, m, 19, .012f);
                    s.cyl(p + Y * .996f, .17f, .025f, steel, 19);
                }
                for (int c = 0; c < 2; c++) {
                    float u = dir * (1.48f + c * 2.55f);
                    s.box({x + u, h * .55f, z}, {1.32f, .079f, .486f}, graphite, .025f);
                    for (int j = -1; j <= 1; j++)
                        s.box({x + u, h * .55f + .05f, z + .13f * j}, {1.22f, .043f, .075f},
                              i % 3 ? brass : steel);
                }
                if (i % 2 == 0) {
                    s.box({x + dir * 1.75f, -1.14f, z + .54f}, {.673f, .59f, 1.82f}, tungsten, .035f);
                    s.cyl({x + dir * 1.75f, -.59f, z}, .239f, .81f, copper, 12);
                    s.cyl({x + dir * 1.75f, -.59f, z + 1.04f}, .239f, .81f, copper, 12);
                }
            }
            for (int i = 0; i < 5; i++) {
                float x = (i * 1.63f + span + 3.4f) * dir;
                s.box({x, 1.26f, 0}, {.85f, .41f, 29}, i % 2 ? nickel : rose, .06f);
                s.box({x, 1.50f, 0}, {.52f, .108f, 29}, i % 2 ? graphite : obsidian, .035f);
                s.box({x, 1.57f, 0}, {.062f, .032f, 29}, i == 0 ? glow(honey * 1.61f) : copper);
            }
        }
        s.pop();
    }
}
inline float deploy(float time, float cue, float len) {
    float x = lin(cue, cue + len, time);
    return sm(.0f, .92f, x) + .024f * g((x - .82f) * 19) * sm(1, .94f, x);
}
void cell(Stage& s, int i, int j, bool macro) {
    float t = s.t, x = i * pitch, z = j * period;
    float c = 24.03f + .112f * i + .105f * j + .049f * randf(37 * i + 89 * j);
    s.push({x, 0, z});
    float bridge = deploy(t, c + .62f, .555f);
    float stack = deploy(t, c + .95f, .527f);
    float pads = deploy(t, c + 1.345f, .48f);
    float connect = deploy(t, c + 1.912f, .504f);
    float join = deploy(t, c + 2.263f, .63f), k = macro ? 1.f : 0.f;
    // Doped island, three fins, one gate and two metallized contacts.
    s.box({0, -.077f, 0}, {1.78f, .16f, 1.574f}, cold, .018f * k);
    s.box({0, .011f, 0}, {1.293f, .042f, 1.462f}, graphite, .015f * k);
    s.box({0, .046f, 0}, {1.215f, .034f, 1.39f}, dielectric, .012f * k);
    if (macro || t < 23.62f) {
        for (int d : {-1, 1}) {
            s.box({d * .764f, .008f, 0}, {.14f, .024f, 1.54f}, nickel, .006f);
            for (int a = -1; a <= 1; a++)
                s.box({d * .764f + .033f * a, .028f, 0}, {.017f, .023f, 1.505f}, a ? graphite : obsidian,
                      .004f);
            for (int a = -5; a <= 5; a++)
                s.box({d * .868f, .013f, a * .13f}, {.053f, .025f, .066f}, a % 4 ? graphite : copper,
                      .006f);
            for (int a = 0; a < 3; a++)
                s.box({0, .03f, (.731f + .019f * a) * d}, {1.35f, .037f, .009f},
                      a % 2 ? nickel : dielectric);
        }
    }
    if (t < c - .41f) {
        s.pop();
        return;
    }
    for (int a = -1; a <= 1; a++) {
        float q = deploy(t, c + .088f * a - .16f, .69f);
        float pos = a * .365f, h = q * .304f;
        if (h <= .001f) continue;
        s.box({pos, .061f + h * .5f, 0}, {.149f, h, 1.227f}, dielectric, .012f * k);
        s.box({pos, .044f + h, 0}, {.161f, .051f, 1.26f}, tungsten, .014f * k);
        if (macro) {
            s.box({pos, .075f + h, 0}, {.132f, .013f, 1.21f}, graphite, .004f);
            float energy = gl((t - c - .45f - a * .054f) * 5.2f);
            for (float d : {-1.f, 1.f}) {
                s.box({pos + d * .081f, .046f + h * .82f, 0}, {.008f, .025f, 1.194f},
                      glow(frost * (.14f + energy * .87f)));
                s.box({pos + d * .081f, .058f + h * .22f, 0}, {.008f, .046f, 1.194f}, nickel);
                s.box({pos + d * .051f, .083f + h, 0}, {.009f, .007f, 1.13f}, steel);
            }
        }
    }
    if (bridge > .001f) {
        for (int d = -2; d <= 1; d++) {
            float h = .399f * bridge;
            V p = {(d + .5f) * .365f, .063f + h * .5f, 0};
            s.box(p, {.176f, h, .346f}, tungsten, .013f * k);
            if (macro) {
                for (float b : {-1.f, 1.f}) {
                    s.box(p + X * (.093f * b), {.019f, h, .34f}, copper, .005f);
                    s.box(p + Z * (.174f * b), {.177f, h, .015f}, oxide, .006f);
                }
            }
        }
    }
    if (stack > .0001f) {
        float cap = .401f + (1 - stack) * .83f;
        float l = 1.34f * sm(.01f, .7f, stack);
        s.box({0, cap + .063f, 0}, {l, .113f, .368f}, graphite, .026f * k);
        s.box({0, cap + .132f, 0}, {l, .037f, .36f}, rose, .009f * k);
        s.box({0, cap + .19f, 0}, {l * .93f, .087f, .282f}, steel, .011f * k);
        if (macro) {
            s.box({0, cap + .244f, 0}, {l * .908f, .025f, .201f}, obsidian, .011f);
            for (int b = -1; b <= 1; b++)
                s.box({0, cap + .253f, b * .06f}, {l * .893f, .019f, .028f}, b ? chrome : brass, .007f);
        }
    }
    for (int b : {-1, 1}) {
        float dz = .496f * b;
        if (pads > .001f) {
            float width = 1.094f * sm(0, .78f, pads);
            for (int a = -1; a <= 1; a++) {
                float p = .365f * a;
                s.box({p, .382f + .081f * pads, dz}, {.239f, .163f * pads, .226f}, rose, .021f * k);
                if (macro) s.box({p, .39f + .164f * pads, dz}, {.186f, .049f * pads, .188f}, brass, .013f);
            }
            float base = .617f + .86f * (1 - pads);
            s.box({0, base, dz}, {width, .142f, .307f}, tungsten, .031f * k);
            s.box({0, base + .081f, dz}, {width, .037f, .282f}, rose, .007f * k);
        }
        if (connect > .0001f) {
            for (int a : {-1, 1}) {
                float p = .347f * a;
                int n = macro ? 26 : 7;
                s.cyl({p, .708f, dz}, .129f, .073f * connect, graphite, n, .011f * k);
                float h = connect * .412f;
                s.cyl({p, .711f + h * .5f, dz}, .086f, h, chrome, n, .006f * k);
                s.cyl({p, .734f + h, dz}, .124f, .078f * connect, copper, n, .013f * k);
                if (macro) {
                    for (int c = 0; c < 3; c++)
                        s.cyl({p, .737f + h * (.1f + .345f * c), dz}, .093f, .014f * connect,
                              c ? nickel : brass, n, .002f);
                }
            }
        }
        if (join > .001f) {
            float base = 1.20f + .56f * (1 - join);
            s.box({0, base, dz}, {1.12f * join, .159f, .306f}, copper, .025f * k);
            s.box({0, base + .089f, dz}, {1.07f * join, .041f, .271f}, rose, .012f * k);
        }
    }
    if (join > .001f) {
        float u = join * .62f;
        s.cyl({.514f, .64f + u * .5f, 0}, .079f, u, tungsten, macro ? 20 : 6);
        s.box({.514f, .632f + u, 0}, {.217f * join, .094f, .197f}, steel, .012f * k);
    }
    s.pop();
}
} // namespace lab
