#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
#include <utility>
#include <cassert>
#include <numeric>
#include <omp.h>
using namespace std;
using U = uint32_t;
constexpr float pi = 3.14159265358979323846f, tau = pi * 2, inf = 1e15f;
inline float sat(float a) {
    return clamp(a, 0.f, 1.f);
}
inline float sq(float a) {
    return a * a;
}
inline float cube(float a) {
    return a * a * a;
}
inline float pow4(float a) {
    return sq(sq(a));
}
inline float pow5(float a) {
    return a * pow4(a);
}
inline float root(float a) {
    return sqrtf(max(0.f, a));
}
inline float fract(float x) {
    return x - floorf(x);
}
inline float tri(float a) {
    return abs(fract(a) - .5f) * 2;
}
inline float st(float x) {
    return x * x * (3 - 2 * x);
}
inline float lin(float a, float b, float x) {
    return sat((x - a) / (b - a));
}
inline float sm(float a, float b, float x) {
    return st(lin(a, b, x));
}
inline float ez(float a, float b, float x) {
    float s = lin(a, b, x);
    return cube(s) * (10 + s * (-15 + 6 * s));
}
inline float easeOut(float a, float b, float x) {
    return 1 - cube(1 - lin(a, b, x));
}
inline float easeIn(float a, float b, float x) {
    return cube(lin(a, b, x));
}
inline float wave(float a, float b, float c, float d, float x) {
    return sm(a, b, x) * sm(d, c, x);
}
inline float g(float x) {
    return 1 / (1 + x * x);
}
inline float gl(float x) {
    return sq(g(x));
}
inline float hit(float t, float cue, float duration = .14f) {
    return t < cue ? 0 : expf((cue - t) / duration);
}
template <typename T> inline T mix(T a, T b, float t) {
    return a + (b - a) * t;
}
inline float interp(float t, initializer_list<pair<float, float>> keys) {
    auto a = *keys.begin();
    for (auto b : keys) {
        if (t <= a.first) return a.second;
        if (t < b.first) return mix(a.second, b.second, sm(a.first, b.first, t));
        a = b;
    }
    return a.second;
}
inline U hash32(U x) {
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    x ^= x >> 16;
    return x;
}
inline float unit(U x) {
    return (x >> 8) * 0x1p-24f;
}
inline float randf(U x) {
    return unit(hash32(x));
}
struct V {
    float x = 0, y = 0, z = 0;
    constexpr V() = default;
    constexpr explicit V(float x) : x(x), y(x), z(x) {}
    constexpr V(float x, float y, float z) : x(x), y(y), z(z) {}
    constexpr V operator-() const { return {-x, -y, -z}; }
    constexpr V operator+(V p) const { return {x + p.x, y + p.y, z + p.z}; }
    constexpr V operator-(V p) const { return {x - p.x, y - p.y, z - p.z}; }
    constexpr V operator*(V p) const { return {x * p.x, y * p.y, z * p.z}; }
    constexpr V operator*(float f) const { return {x * f, y * f, z * f}; }
    constexpr V operator/(float f) const { return (*this) * (1 / f); }
    void operator+=(V a) { *this = *this + a; }
    void operator-=(V a) { *this = *this - a; }
    void operator*=(float a) { *this = *this * a; }
    float& operator[](int idx) { return (&x)[idx]; }
    float len2() const { return x * x + y * y + z * z; }
    float len() const { return sqrtf(len2()); }
    float top() const { return max(x, max(y, z)); }
    float lum() const { return .2126f * x + .7152f * y + .0722f * z; }
};
constexpr V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1), one(1);
constexpr V frost(.67f, .825f, 1), cyan(.015f, .75f, 1.14f), teal(.012f, .52f, .58f), warm(1, .88f, .71f),
    honey(1, .39f, .07f), ember(1, .145f, .006f);
inline V operator*(float a, V b) {
    return b * a;
}
inline V vecabs(V a) {
    return V(abs(a.x), abs(a.y), abs(a.z));
}
inline V expv(V a) {
    return V(expf(a.x), expf(a.y), expf(a.z));
}
inline V positive(V a) {
    return V(max(0.f, a.x), max(0.f, a.y), max(0.f, a.z));
}
inline V norm(V a) {
    return a * (1.f / sqrtf(max(1.e-25f, a.len2())));
}
inline float dot(V a, V b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline V cross(V a, V b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline V reflect(V d, V n) {
    return d - n * (2 * dot(n, d));
}
inline V tangent(V n) {
    return norm(cross(n, abs(n.y) < .87f ? Y : Z));
}
inline V cir(float a, float radius = 1) {
    return {radius * cosf(a), radius * sinf(a), 0};
}
inline V xz(float a, float radius = 1) {
    return {radius * cosf(a), 0, radius * sinf(a)};
}
struct Rot {
    V x = X, y = Y, z = Z;
    V operator*(V a) const { return x * a.x + y * a.y + z * a.z; }
    Rot operator*(Rot b) const { return {(*this) * b.x, (*this) * b.y, (*this) * b.z}; }
    Rot inv() const { return {{x.x, y.x, z.x}, {x.y, y.y, z.y}, {x.z, y.z, z.z}}; }
};
inline Rot rz(float a) {
    float c = cosf(a), s = sinf(a);
    return {{c, s, 0}, {-s, c, 0}, Z};
}
inline Rot rx(float a) {
    float c = cosf(a), s = sinf(a);
    return {X, {0, c, s}, {0, -s, c}};
}
inline Rot ry(float a) {
    float c = cosf(a), s = sinf(a);
    return {{c, 0, -s}, Y, {s, 0, c}};
}
inline Rot axis(V n, float a) {
    n = norm(n);
    V l = tangent(n);
    Rot t = {l, cross(n, l), n};
    return t * rz(a) * t.inv();
}
struct RNG {
    U seed;
    U u() { return hash32(seed += 0x9e3779b9); }
    float f() { return unit(u()); }
    float z() { return f() * 2 - 1; }
    float n() { return (f() + f() + f() + f() - 2) * 1.73205f; }
    float range(float a, float b) { return mix(a, b, f()); }
    V vec() { return {z(), z(), z()}; }
    V dir() {
        float c = z();
        return cir(f() * tau, root(1 - c * c)) + Z * c;
    }
};
inline float noise(float x, float y) {
    const static array<float, 512 * 512> a = []() {
        array<float, 512 * 512> b{};
        for (U i = 0; i < b.size(); i++)
            b[i] = 2 * randf(i + 137) - 1;
        return b;
    }();
    int i = floorf(x), j = floorf(y);
    float u = st(x - i), v = st(y - j);
    int l = i & 511, r = (i + 1) & 511, m = (j & 511) << 9, n = ((j + 1) & 511) << 9;
    return mix(mix(a[l + m], a[r + m], u), mix(a[l + n], a[r + n], u), v);
}
inline float noise(V p) {
    int z = floorf(p.z);
    float t = st(p.z - z);
    float x = p.x + z * 31, y = p.y + z * 57;
    return mix(noise(x, y), noise(x + 31, y + 57), t);
}
inline float fb(V p, int oct = 5) {
    float out = 0, w = .56f;
    for (int i = 0; i < oct; i++) {
        out += noise(p) * w;
        p = V{p.z - p.x, p.x + p.z, p.y * 1.4142136f} * 1.46f + V{11, 6, 23};
        w *= .514f;
    }
    return out;
}
inline float fb2(float x, float y, int oct = 5) {
    float out = 0, w = .56f;
    for (int i = 0; i < oct; i++) {
        out += noise(x, y) * w;
        float q = x * 1.64f - y * 1.21f;
        y = y * 1.64f + x * 1.21f;
        x = q + 13;
        w *= .52f;
    }
    return out;
}
