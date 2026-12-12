#pragma once
#include "stage.h"
namespace engine {
constexpr Mat armor = {Panel, {.221f, .239f, .263f}, .243f}, sleek = {Panel, {.054f, .062f, .069f}, .196f};
constexpr Mat rotor = {Panel, {.114f, .13f, .154f}, .249f};
constexpr Mat pcb = {Board, {.014f, .029f, .031f}, .323f, 1};
// Angled bar, lying along a shoulder of the cooler.
void girder(Stage& s, V a, V b, float h, float w, Mat m, float bevel = 0) {
    V mid = (a + b) * .5f, d = b - a;
    s.push(mid, ry(-atan2f(d.z, d.x)));
    s.box({}, {d.len(), h, w}, m, bevel);
    s.pop();
}
void bolt(Stage& s, V pos, float scale) {
    s.push(pos, {}, scale);
    s.cyl({}, .126f, .034f, obsidian, 24, .008f);
    s.cyl(Y * .024f, .093f, .031f, moly, 20, .011f);
    s.cyl(Y * .04f, .046f, .006f, obsidian, 6);
    s.pop();
}
// A twisted blade has a curved planform; the two cambers share one
// leading edge. Its pitch decreases as it approaches the shroud.
void fan(Stage& s, float angle, int detail) {
    int count = detail == 2 ? 120 : 42;
    s.cyl(Y * (-.094f), 2.42f, .059f, obsidian, count);
    s.band({}, 2.399f, 0, 2.399f, .495f, graphite, count);
    s.band({}, 2.399f, .495f, 2.487f, .53f, palladium, count);
    s.band({}, 2.487f, .53f, 2.683f, .499f, sleek, count);
    s.band({}, 2.683f, .499f, 2.728f, .449f, steel, count);
    s.band({}, 2.728f, .449f, 2.728f, -.16f, moly, count);
    if (detail == 2) {
        s.band({}, 2.437f, .514f, 2.449f, .526f, brass, count);
        s.band({}, 2.63f, .51f, 2.653f, .508f, obsidian, count);
        s.band({}, 2.68f, .506f, 2.697f, .489f, chrome, count);
        for (int i = 0; i < 14; i++) {
            float theta = i * tau / 14;
            s.band({}, 2.521f, .528f, 2.61f, .518f, i % 2 ? moly : armor, 5, theta, theta + .213f);
        }
    }
    s.push({}, ry(angle));
    int steps = detail == 2 ? 11 : 3, columns = detail == 2 ? 4 : 1;
    for (int i = 0; i < 11; i++) {
        float a = tau * i / 11;
        U first = s.vertices.size();
        for (int j = 0; j <= steps; j++) {
            float u = j / float(steps), r = .554f + u * 1.779f;
            float mid = a + .61f * sq(u) - .022f * u;
            for (int k = 0; k <= columns; k++) {
                float v = float(k) / columns;
                float rad = mid + (v - .5f) * (.57f - .091f * u - .069f * sq(u));
                float y = .239f + .35f * (.5f - v) + .045f * sinf(pi * v) - .041f * u -
                          .056f * tanhf(v * 6 - 3) * u;
                V normal = norm(Y + xz(rad + pi * .5f, .31f + .24f * v) + xz(rad, -.47f * u));
                U id = s.vert(xz(rad, r) + Y * y, normal);
                if (k > 0 && j > 0) {
                    int n = columns + 1;
                    s.quad(id, id - 1, id - n - 1, id - n, rotor);
                }
            }
        }
        if (detail == 2) {
            for (int k : {0, columns})
                for (int j = 1; j <= steps; j++) {
                    U id = first + j * (columns + 1) + k;
                    auto other = s.vertices[id - columns - 1], here = s.vertices[id];
                    V down = s.rot * Y * (-.04f * s.scale);
                    V nor = norm(cross(here.p - other.p, down));
                    U index = s.vertices.size();
                    for (auto v : {here.p, other.p, other.p + down, here.p + down})
                        s.vertices.push_back({v, nor, {}});
                    s.quad(index, index + 1, index + 2, index + 3, k == 0 ? moly : graphite);
                }
        }
    }
    s.cyl(Y * .234f, .636f, .538f, obsidian, count, .042f);
    s.cyl(Y * .524f, .581f, .055f, moly, count, .014f);
    s.cyl(Y * .559f, .539f, .022f, sleek, count, .009f);
    if (detail == 2) {
        for (int i = 0; i < 7; i++) {
            float r = .28f + i * .033f;
            s.band({}, r, .571f, r + .008f, .572f, graphite, 68);
        }
        s.cyl(Y * .578f, .253f, .024f, graphite, 44, .009f);
        s.box(Y * .594f, {.309f, .007f, .02f}, steel);
    }
    s.pop();
}
void circuitry(Stage& s) {
    float t = s.t;
    float board = ez(34.17f, 34.98f, t);
    if (t < 34.17f) return;
    s.push(Y * (-.495f - 2.01f * (1 - board)));
    s.box({}, {14.41f, .19f, 5.86f}, pcb, .042f);
    s.box(-Y * .184f, {14.61f, .174f, 6.021f}, pcb, .046f);
    s.box(-Y * .282f, {14.638f, .09f, 6.031f}, pcb, .029f);
    if (t < 34.4f) {
        s.pop();
        return;
    }
    float fold = ez(34.4f, 35.12f, t);
    for (int b : {-1, 1}) {
        for (int i = 0; i < 5; i++) {
            int j = i - 2;
            float k = .816f * i * 0.1f;
            float up = ez(34.56f + k, 35.27f + k * .35f, t);
            V q = {b * (1.84f + .2f * (1 - up)), .215f * up, j * .923f};
            s.box(q, {.487f, .24f * up, .778f}, mica, .026f);
            s.box(q + Y * (.125f * up), {.441f, .021f * up, .715f}, graphite, .007f);
            for (int h = -3; h <= 3; h++) {
                s.box(q + V{b * .243f, -.034f * up, .089f * h}, {.108f, .084f * up, .049f}, nickel, .007f);
            }
        }
        for (int i = -5; i <= 5; i++) {
            float up = ez(34.7f + .023f * i, 35.26f + .024f * i, t);
            V q = {b * 2.527f, .181f * up, i * .458f};
            s.box(q, {.561f, .236f * up, .405f}, ceramic, .024f);
            s.box(q + Y * .124f, {.541f, .126f * up, .341f}, moly, .023f);
            V p = {b * 3.13f, .205f * up, i * .438f};
            s.cyl(p, .154f, .364f * up, graphite, 24, .012f);
            s.cyl(p + Y * (.18f * up), .153f, .031f * up, nickel, 24, .008f);
            s.cyl(p + Y * (.198f * up), .107f, .004f * up, ceramic, 24);
        }
        for (int i = -5; i <= 5; i++) {
            for (int j = 0; j < 5; j++) {
                V q = {b * (3.72f + .62f * j), .171f * fold, i * .457f};
                s.box(q, {.487f, .176f * fold, .343f}, j == 2 ? obsidian : sleek, .031f);
                for (int h : {-1, 1}) {
                    s.box(q + X * (h * .193f), {.073f, .183f * fold, .345f}, moly, .014f);
                }
            }
        }
    }
    s.box({-1.8f, 0, 2.994f}, {7.532f, .12f, .612f}, pcb, .02f);
    for (int i = 0; i < 82; i++) {
        if (i == 14 || i == 15) continue;
        s.box({-5.466f + i * .09f, .061f, 3.127f}, {.07f, .013f, .337f}, brass, .005f);
    }
    s.pop();
}
// The heat spreader, fin banks, fan assemblies and perimeter spine each
// have their own approach vector. The slit echoes the flaw in the mineral.
void cooler(Stage& s) {
    float t = s.t;
    if (t < 34.968f) return;
    float settle = ez(34.97f, 35.67f, t);
    float cold = 6.85f * (1 - settle);
    s.push({2.26f * (1 - settle), cold, 1.03f * (1 - settle)}, ry(-.71f * (1 - settle)));
    s.box({0, .109f, 0}, {3.37f, .157f, 3.11f}, copper, .058f);
    s.box({0, .23f, 0}, {3.51f, .152f, 3.28f}, moly, .049f);
    s.box({0, .412f, 0}, {3.207f, .234f, 2.94f}, sleek, .046f);
    for (int i = -4; i <= 4; i++) {
        float z = i * .328f;
        s.link({-2.81f, .51f, z}, {2.81f, .51f, z}, .118f, i % 2 ? copper : lab::rose, 14);
    }
    s.pop();
    if (t < 35.11f) return;
    for (int b : {-1, 1}) {
        float approach = ez(35.127f + b * .052f, 35.688f + b * .061f, t);
        s.push({(4.273f + 9.6f * (1 - approach)) * b, 0, 0});
        s.box({0, .18f, 0}, {5.919f, .139f, 5.59f}, graphite, .025f);
        for (int i = -34; i <= 34; i++) {
            float x = i * .084f;
            float rise = 1 - ez(35.15f + .0033f * i, 35.747f + .0034f * i, t);
            float gap = .034f * sq(sinf(.25f * i + .25f * b));
            s.box({x, .468f + rise * 2.2f, 0}, {.035f, .537f + gap, 5.487f}, i % 11 ? moly : steel, .006f);
        }
        for (int i : {-1, 1}) {
            s.box({0, .43f, 2.76f * i}, {5.92f, .29f, .116f}, sleek, .032f);
            s.box({0, .353f, 2.81f * i}, {5.91f, .048f, .071f}, moly, .014f);
        }
        s.pop();
    }
    if (t < 35.43f) return;
    for (int d : {-1, 1}) {
        float q = ez(35.487f + .073f * d, 36.126f + .073f * d, t);
        float fly = 1 - q;
        float yaw = .36f + 2.49f * sm(35.44f, 36.68f, t) + 6.26f * sq(max(0.f, t - 36.13f));
        s.push({d * (4.125f + 5.6f * fly), .88f + 7.25f * fly, fly * .936f}, rx(fly * .64f));
        fan(s, d * yaw, 2);
        s.pop();
    }
    float latch = ez(35.58f, 36.317f, t);
    if (t < 35.58f) return;
    float pulse = hit(t, 36.318f, .205f);
    float edge = sm(36.1f, 36.47f, t);
    s.push(Y * ((1 - latch) * 8.21f));
    for (int i = -12; i <= 12; i++) {
        float x = i * .108f;
        float z = 2.665f - .32f * abs(x);
        s.box({x, .902f, 0}, {.048f, .553f, z * 2}, i % 4 ? moly : steel, .014f);
    }
    for (int b : {-1, 1}) {
        s.box({0, .897f, b * 2.886f}, {14.424f, .921f, .233f}, sleek, .055f);
        s.box({0, 1.382f, b * 2.853f}, {14.651f, .223f, .333f}, armor, .053f);
        s.box({0, 1.491f, b * 2.752f}, {14.23f, .04f, .064f}, steel, .011f);
        s.box({0, .487f, b * 3.001f}, {14.372f, .053f, .039f}, moly, .011f);
        s.box({0, .986f, b * 3.017f}, {9.976f, .192f, .06f}, obsidian, .03f);
        s.box({0, .99f, b * 3.054f}, {9.71f, .048f, .021f}, glow(cyan * (edge * .54f + 1.54f * pulse)),
              .008f);
        for (int a = -8; a <= 8; a++) {
            float x = 5.966f + a * .101f;
            for (int j : {-1, 1})
                s.box({j * x, .918f, b * 3.019f}, {.057f, .503f, .038f}, moly, .009f);
        }
        for (int i : {-1, 1}) {
            s.box({7.052f * i, .47f, b * 2.8f}, {.512f, 1.58f, .441f}, sleek, .058f);
            bolt(s, {6.964f * i, 1.509f, b * 2.77f}, .835f);
            V a = {i * .393f, 1.356f, .227f * b}, c = {2.751f * i, 1.356f, 2.811f * b};
            girder(s, a, c, .226f, .532f, armor, .044f);
            girder(s, a + Y * .119f, c + Y * .119f, .023f, .402f, sleek, .008f);
            girder(s, a + Y * .133f, c + Y * .133f, .019f, .034f, i * b == 1 ? steel : graphite);
            V h = {6.049f * i, 1.292f, 2.78f * b}, k = {7.168f * i, 1.292f, 1.229f * b};
            girder(s, h, k, .303f, .372f, sleek, .044f);
            girder(s, h + Y * .152f, k + Y * .152f, .041f, .113f, armor, .014f);
        }
        s.box({b * 7.155f, .702f, 0}, {.279f, 1.213f, 5.716f}, sleek, .066f);
        s.box({b * 7.159f, 1.369f, 0}, {.297f, .248f, 5.724f}, armor, .034f);
        for (int j = -16; j <= 16; j++)
            s.box({7.307f * b, .63f, j * .16f}, {.063f, .843f, .085f}, graphite, .012f);
    }
    s.push({0, 1.444f, 0}, ry(-.255f));
    s.box({}, {1.464f, .243f, 1.717f}, armor, .084f);
    s.box(Y * .109f, {1.329f, .098f, 1.552f}, graphite, .039f);
    s.box(Y * .16f, {1.203f, .028f, 1.456f}, obsidian, .01f);
    for (int i = -9; i <= 9; i++) {
        s.box({i * .064f, .19f, 0}, {.032f, .031f, 1.34f},
              i == 0 ? glow(cyan * (edge * 1.33f + pulse * 2)) : sleek, .009f);
    }
    s.pop();
    s.pop();
    if (t > 35.86f) {
        float lock = ez(35.86f, 36.37f, t);
        s.push(X * (-7.415f - 7.8f * (1 - lock)));
        s.box({0, .302f, 0}, {.103f, 2.319f, 6.79f}, moly, .027f);
        s.box({.19f, .306f, 3.412f}, {.462f, 2.32f, .112f}, nickel, .025f);
        for (int j = -14; j <= 14; j++) {
            s.box({-.057f, .936f, .213f * j}, {.015f, .812f, .113f}, obsidian);
        }
        for (int j = -1; j <= 1; j++) {
            s.box({-.077f, -.086f, 1.68f * j}, {.066f, .651f, 1.52f}, palladium, .034f);
            s.box({-.122f, -.086f, 1.68f * j}, {.033f, .477f, 1.335f}, obsidian, .013f);
        }
        s.pop();
    }
}
} // namespace engine
