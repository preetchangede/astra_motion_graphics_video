#pragma once
#include "stage.h"
template <class T> struct Grid {
    int w, h;
    vector<T> pix;
    Grid(int w, int h) : w(w), h(h), pix(w * h) {}
    T& at(int i, int j) { return pix[i + j * w]; }
    T edge(int i, int j) const { return pix[clamp(i, 0, w - 1) + w * clamp(j, 0, h - 1)]; }
    T get(float x, float y) const {
        x = clamp(x, 0.f, w - 1.001f);
        y = clamp(y, 0.f, h - 1.001f);
        int i = x, j = y;
        const T* p = pix.data() + i + j * w;
        return mix(mix(p[0], p[1], x - i), mix(p[w], p[w + 1], x - i), y - j);
    }
    void blur() {
        vector<T> tmp(w * h);
#pragma omp parallel for schedule(static)
        for (int j = 0; j < h; j++) {
            const T* p = pix.data() + j * w;
            for (int i = 0; i < w; i++)
                tmp[j * w + i] = (p[i] * 6 + (p[max(0, i - 1)] + p[min(w - 1, i + 1)]) * 4 +
                                  p[max(0, i - 2)] + p[min(w - 1, i + 2)]) *
                                 (1.f / 16);
        }
#pragma omp parallel for schedule(static)
        for (int j = 0; j < h; j++) {
            for (int i = 0; i < w; i++) {
                const T* p = tmp.data() + i;
                at(i, j) = (p[j * w] * 6 + (p[max(0, j - 1) * w] + p[min(h - 1, j + 1) * w]) * 4 +
                            p[max(0, j - 2) * w] + p[min(h - 1, j + 2) * w]) *
                           (1.f / 16);
            }
        }
    }
    void down(Grid& g) {
#pragma omp parallel for schedule(static)
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++) {
                const T* p = &g.at(i * 2, j * 2);
                at(i, j) = (p[0] + p[1] + p[g.w] + p[g.w + 1]) * .25f;
            }
    }
};
struct Plate : Grid<V> {
    Grid<float> z;
    float k;
    Plate(int w, int h) : Grid(w, h), z(w, h), k(h / 1080.f) {}
    void dotPx(float x, float y, V c) {
        if (x < 0 || y < 0 || x >= w - 1 || y >= h - 1) return;
        int i = x, j = y;
        V* p = &at(i, j);
        float a = x - i, b = y - j;
        p[0] += c * ((1 - a) * (1 - b));
        p[1] += c * (a * (1 - b));
        p[w] += c * ((1 - a) * b);
        p[w + 1] += c * (a * b);
    }
    V project(const Camera& cam, V p) const {
        V q = cam.project(p);
        return {q.x * h + w * .5f - .5f, h * .5f - q.y * h - .5f, q.z};
    }
    void disk(V p, float r, V c, float softness = 1) {
        if (p.z < 0) return;
        r *= k;
        if (r < .82f) {
            dotPx(p.x, p.y, c * (r * r * 1.58f));
            return;
        }
        float ir = 1 / (r * r);
        for (int j = max(0, int(p.y - r)); j <= min(h - 1, int(p.y + r)); j++)
            for (int i = max(0, int(p.x - r)); i <= min(w - 1, int(p.x + r)); i++) {
                float d = sq(i - p.x) + sq(j - p.y);
                float a = 1 - d * ir;
                if (a > 0) at(i, j) += c * mix(sat(a * r * .77f), a * a, softness);
            }
    }
    void line(V p, V q, V c, float weight = 1) {
        if (min(p.z, q.z) < 0 || min(p.x, q.x) > w || min(p.y, q.y) > h || max(p.x, q.x) < 0 ||
            max(p.y, q.y) < 0)
            return;
        V d = q - p;
        float len = root(sq(d.x) + sq(d.y));
        int n = int(len * 1.22f) + 1;
        d *= 1.f / n;
        p += d * .5f;
        c *= weight * len * k / n;
        for (int i = 0; i < n; i++, p += d)
            dotPx(p.x, p.y, c);
    }
    void filament(V p, float radius, V c, float az = 0) {
        disk(p, 20 * radius, c * .011f);
        disk(p, 6 * radius, c * .094f);
        disk(p, 1.3f * radius, c * 1.4f);
        for (int j : {-1, 1}) {
            V a = cir(az, j * radius * 12 * k);
            for (int i = 0; i < 16; i++)
                line(p + a * (i * .0625f), p + a * ((i + 1) * .0625f), c,
                     .15f * radius * sq(1 - i * .0625f));
        }
    }
    void shade(const Stage& scene, float jitterx, float jittery);
    void lens(const Stage& s);
    void overlay(const Stage& s);
    void sparks(const Stage& s);
    void neurons(const Stage& s);
    void type(float time);
    vector<unsigned char> grade(const Stage& s, int frame);
};
void Plate::shade(const Stage& s, float jitterx, float jittery) {
#pragma omp parallel for schedule(dynamic, 6)
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            V d = s.cam.dir((i + .5f + jitterx - w * .5f) / h, (h * .5f - j - .5f - jittery) / h);
            float depth = inf;
            V light = s.trace(s.cam.eye, d, depth);
            at(i, j) = light;
            z.at(i, j) = depth * dot(s.cam.front, d);
        }
    }
}
void Plate::lens(const Stage& s) {
    // Post-process short-range occlusion. The opposite sample rejects
    // smooth gradients on tilted planes, leaving the contact edges.
    if (s.ao > 0) {
        const int n = s.quality ? 6 : 3;
#pragma omp parallel for schedule(static)
        for (int j = 0; j < h; j++) {
            for (int i = 0; i < w; i++) {
                float d = z.at(i, j);
                if (d > 1e10f) continue;
                float o = 0;
                float q = d / (s.cam.focal * h);
                for (int r = 0; r < n; r++) {
                    float x = 1 + (2.7f + 3.15f * r) * k;
                    int a = lroundf(x * cosf(2.4f * r)), b = lroundf(x * sinf(2.4f * r));
                    float up = (d - z.edge(i + a, j + b)) / (q * x),
                          dn = (d - z.edge(i - a, j - b)) / (q * x);
                    o += sat(.91f * (up + dn) - .14f) * (sat(up) * g(up * .28f) + sat(dn) * g(dn * .28f));
                }
                at(i, j) *= max(.25f, 1 - s.ao * o * (.61f / n));
            }
        }
    }
    if (s.cam.aperture < .01f) return;
    // Gather a depth-gated golden-angle disc. The near sheet can softly
    // occlude the far sheet without allowing background into a sharp edge.
    Grid<V> copy = *this;
    int count = s.quality ? 25 : 12;
    V taps[32];
    for (int i = 0; i < count; i++)
        taps[i] = cir(i * 2.399963f, sqrtf((i + .55f) / count));
#pragma omp parallel for schedule(dynamic, 6)
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            float depth = z.at(i, j);
            if (depth > 1e10f) continue;
            float a = min(26.f, s.cam.aperture * abs(s.cam.focus / depth - 1)) * k;
            if (a < .52f) continue;
            float strength = sm(.52, 1.6, a);
            V sum = copy.at(i, j);
            float total = 1;
            float u = randf(U(j * w + i)) - .5f;
            V r = cir(u * 1.54f, a);
            for (int s = 0; s < count; s++) {
                int x = i + lroundf(taps[s].x * r.x - taps[s].y * r.y);
                int y = j + lroundf(taps[s].x * r.y + taps[s].y * r.x);
                float d = z.edge(x, y);
                float weight = d < depth * .94f ? .02f : 1;
                sum += copy.edge(x, y) * weight;
                total += weight;
            }
            at(i, j) = mix(at(i, j), sum / total, strength);
        }
}
inline float film(float x) {
    // smooth toe and shoulder on linear intensity
    x = max(0.f, x);
    float a = (x * (2.51f * x + .03f)) / (x * (2.43f * x + .59f) + .14f);
    return sat(sqrtf(a));
}
vector<unsigned char> Plate::grade(const Stage& s, int f) {
    Grid<V> half(w / 2, h / 2), near(w / 4, h / 4), eighth(w / 8, h / 8), mid(w / 16, h / 16),
        coarse(w / 32, h / 32), far(w / 64, h / 64);
    half.down(*this);
#pragma omp parallel for
    for (size_t i = 0; i < half.pix.size(); i++) {
        V& a = half.pix[i];
        float b = a.top() * s.exposure;
        a *= sm(.058f, .89f, b) * 5 / (5 + b);
    }
    near.down(half);
    eighth.down(near);
    mid.down(eighth);
    coarse.down(mid);
    far.down(coarse);
    near.blur();
    mid.blur();
    far.blur();
    far.blur();
#pragma omp parallel for
    for (int j = 0; j < near.h; j++)
        for (int i = 0; i < near.w; i++) {
            V b = mid.get((i - 1.5f) * .25f, (j - 1.5f) * .25f),
              c = far.get((i - 7.5f) / 16, (j - 7.5f) / 16);
            near.at(i, j) = (near.at(i, j) * .78f + b * .62f + c * .54f) * s.bloom +
                            (b * .32f + c * .38f) * V{1, .32f, .094f} * s.halation;
        }
    vector<unsigned char> out(w * h * 3);
#pragma omp parallel for schedule(static)
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            float x = (i + .5f - w * .5f) / h, y = (j + .5f - h * .5f) / h, r = x * x + y * y;
            V color = at(i, j);
            if (s.dispersion > 0) {
                float d = k * s.dispersion * (.28f + r);
                color.x = get(i + x * d, j + y * d).x;
                color.z = get(i - x * d, j - y * d).z;
            }
            V b = near.get((i - 1.5f) * .25f, (j - 1.5f) * .25f);
            float vignette = 1 / (1 + s.vignette * r * (1 + r));
            color = (color + b) * (vignette * s.exposure);
            float l = color.lum();
            color = mix(color, V(l), .16f * sm(1.15f, 6.f, l));
            float n = (randf(i + w * j + hash32(f + 83)) + randf(i + w * j + 207) - 1) * s.grain;
            n *= .009f + .011f * sm(.004f, .13f, l);
            auto conv = [&](float value) {
                float v = film(value);
                v = (v - .18f) * s.contrast + .18f;
                return (unsigned char)(sat((v + n) * (1 - s.black)) * 255 + .5f);
            };
            int p = (i + w * j) * 3;
            out[p] = conv(color.x);
            out[p + 1] = conv(color.y);
            out[p + 2] = conv(color.z);
        }
    return out;
}
