#pragma once
#include "stage.h"
constexpr Mat silver{Metal, {.69f, .715f, .73f}, .192f}, blueiron{Black, {.041f, .059f, .093f}, .29f},
    slate{Black, {.09f, .117f, .16f}, .36f}, pitch{Carbon, {.014f, .016f, .021f}, .54f},
    ink{Metal, {.057f, .063f, .08f}, .42f}, firegold{Metal, {.875f, .39f, .079f}, .276f},
    electrum{Metal, {.92f, .705f, .347f}, .238f}, chalk{Porcelain, {.64f, .634f, .602f}, .44f},
    wrap{Foil, {.98f, .58f, .136f}, .246f};
constexpr V apricot{1, .347f, .075f}, vanilla{1, .72f, .37f}, arc{.115f, .454f, 1}, spark{.517f, .81f, 1};
inline V bez(V a, V b, V c, V d, float u) {
    float v = 1 - u;
    return a * cube(v) + b * (3 * sq(v) * u) + c * (3 * sq(u) * v) + d * cube(u);
}
template <class Path> void sweep(Stage& s, Path path, float radius, Mat m, int steps = 20, int sides = 8) {
    U first = s.vertices.size();
    V old{}, side;
    for (int i = 0; i <= steps; i++) {
        float l = float(i) / steps;
        V p = path(l), v = norm(path(min(1.f, l + .002f)) - path(max(0.f, l - .002f)));
        side = i ? norm(side - v * dot(side, v)) : tangent(v);
        V h = cross(v, side);
        for (int j = 0; j <= sides; j++) {
            float phi = tau * j / sides;
            V r = side * cosf(phi) + h * sinf(phi);
            U u = s.vert(p + r * radius, r, {l, j / float(sides), radius});
            if (i && j) s.quad(u, u - 1, u - sides - 2, u - sides - 1, m);
        }
        old = p;
    }
    (void)first;
}
inline void hose(Stage& s, V a, V b, V c, V d, float r, Mat m, int steps = 20, int sides = 8) {
    sweep(s, [&](float t) { return bez(a, b, c, d, t); }, r, m, steps, sides);
}
inline Rot face(V up, V side = X) {
    V h = norm(up);
    V q = norm(cross(side, h));
    return {cross(h, q), h, q};
}
inline void nut(Stage& s, V p, float r, Mat m = steel, int n = 12) {
    s.cyl(p, r, r * .41f, m, n);
    s.cyl(p + Y * (r * .215f), r * .54f, r * .04f, pitch, 6);
}
inline void truss(Stage& s, V p, V axis0, V side, float width, int n, float r, Mat m = steel) {
    V h = norm(side) * (.5f * width), v = norm(cross(axis0, h)) * (.5f * width);
    V l[4] = {h + v, h - v, -h - v, v - h};
    for (int j = 0; j < 4; j++) {
        s.link(p + l[j], p + l[j] + axis0, r, m, 6);
        for (int i = 0; i < n; i++) {
            V a = p + axis0 * (float(i) / n), b = a + axis0 * (1.f / n);
            s.link(a + l[j], a + l[(j + 1) % 4], r * .61f, m, 5);
            s.link(a + l[(j + i % 2) % 4], b + l[(j + 1 - i % 2) % 4], r * .65f, m, 5);
        }
    }
}
