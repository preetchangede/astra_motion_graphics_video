#pragma once
#include "stage.h"
namespace titles {
struct Letterform {
    int w, h;
    float x, y, caret;
    vector<unsigned char> pixels;
    float alpha(float x, float y) const {
        x -= .5f;
        y -= .5f;
        if (x < 0 || y < 0 || x >= w - 1 || y >= h - 1) return 0;
        int i = x, j = y;
        const auto* q = &pixels[j * w + i];
        return mix(mix(float(q[0]), float(q[1]), x - i), mix(float(q[w]), float(q[w + 1]), x - i), y - j);
    }
    void draw(Plate& p, float left, float base, V color, float scale = 1) const {
        float x0 = (left + x * scale) * p.k, y0 = (base + y * scale) * p.k;
        int taps = clamp(int(3.5f / (scale * p.k) + .5f), 1, 7);
        float f = 4.f / (scale * p.k);
        color *= 1.f / (255 * taps * taps);
        for (int j = max(0, int(y0)); j <= min(p.h - 1, int(y0 + h / f)); j++)
            for (int i = max(0, int(x0)); i <= min(p.w - 1, int(x0 + w / f)); i++) {
                float a = 0;
                for (int ky = 0; ky < taps; ky++)
                    for (int kx = 0; kx < taps; kx++)
                        a += alpha((i - x0 + (kx + .5f) / taps) * f, (j - y0 + (ky + .5f) / taps) * f);
                p.at(i, j) += color * a;
            }
    }
};
struct Line {
    vector<Letterform> letters;
    float width, cap;
    void load(FILE* f) {
        auto read = [&](auto& x) {
            if (fread(&x, sizeof(x), 1, f) != 1) exit(9);
        };
        int count;
        read(count);
        read(width);
        read(cap);
        if (count <= 0 || count > 256) exit(9);
        letters.resize(count);
        for (auto& g : letters) {
            read(g.w);
            read(g.h);
            read(g.x);
            read(g.y);
            read(g.caret);
            g.pixels.resize(g.w * g.h);
            if (fread(g.pixels.data(), 1, g.w * g.h, f) != g.pixels.size()) exit(9);
        }
    }
};
inline const Line& text(int id) {
    static auto fonts = []() {
        auto f = fopen("build/type.bin", "rb");
        int n;
        if (!f || fread(&n, 4, 1, f) != 1 || n < 3) abort();
        vector<Line> v(n);
        for (auto& a : v)
            a.load(f);
        fclose(f);
        return v;
    }();
    return fonts.at(id);
}
inline void write(Plate& p, int id, float x, float y, V c, float size = 1, float align = 0,
                  float track = 0) {
    if (c.top() <= 0) return;
    const auto& r = text(id);
    int n = (int)r.letters.size();
    float base = y + r.cap * .5f * size;
    x -= align * (r.width * size + track * (n - 1)) * .5f;
    for (int i = 0; i < n; i++)
        r.letters[i].draw(p, x + track * (i - .5f * (n - 1)), base, c, size);
}
inline void signal(Plate& p, const Stage& s, bool last) {
    const auto& r = text(last ? 1 : 0);
    float v = s.t - (last ? 148.32f : 0);
    int clock = int(v * 24);
    const int ons[13] = {23, 26, 28, 30, 32, 35, 41, 45, 48, 50, 52, 56, 60};
    float z = last ? 0 : ez(3.09f, 4.58f, v);
    float left = 960 + (.5f * r.width) * (1 - ez(.39f, 1.26f, v));
    float advance = -r.width * .5f;
    float sc = expf(1.982f * z);
    float center = left - (.5f * r.width + 4.f) * z;
    float alpha = last ? sm(0, .14f, v) * sm(3.19f, 3.015f, v) : sm(.12f, .28f, v);
    V c = V{.99f, 1.05f, 1.12f} * alpha;
    for (int i = 0; i < 13; i++) {
        if (clock < ons[i]) break;
        float h = sm(ons[i] - .3f, ons[i] + 1.19f, clock);
        auto& g = r.letters[i];
        g.draw(p, center - (sc - 1) * r.width * .5f, 540 + (r.cap * .5f + 1 - h) * sc,
               c * ((.49f + .51f * h) * sm(.72f, .17f, z)), sc);
        advance = g.caret;
    }
    if ((clock >= 10 && clock < 18) || (clock >= 65 && clock < 73)) return;
    float x = p.k * (center + advance + 3 * z);
    float a = p.k * mix(1.57f, 34.f, pow4(z)), b = p.k * 26.5f * sc;
    V col = mix(c, V{3.4f, 1.48f, .23f}, z);
    for (int j = max(0, int(p.h / 2 - b - 2)); j < min(p.h, int(p.h / 2 + b + 2)); j++)
        for (int i = max(0, int(x - a - 2)); i < min(p.w, int(x + a + 2)); i++) {
            float f = sat(a + .5f - abs(i + .5f - x)) * sat(b + .5f - abs(j + .5f - p.h * .5f));
            p.at(i, j) += col * f;
        }
}
} // namespace titles
