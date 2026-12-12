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
    void draw(Plate& p, float left, float base, V color) const {
        float x0 = (left + x) * p.k, y0 = (base + y) * p.k;
        int taps = clamp(int(4 / p.k + .5f), 3, 8);
        float f = 4.f / p.k;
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
struct Type {
    Line terminal, title;
    Type() {
        FILE* f = fopen("build/type.bin", "rb");
        if (!f) {
            fprintf(stderr, "Run python3 pipeline/type.py before rendering the end titles.\n");
            exit(8);
        }
        terminal.load(f);
        title.load(f);
        fclose(f);
    }
};
} // namespace titles
void Plate::type(float time) {
    static const titles::Type type;
    int frame = lroundf(time * 30);
    if (frame >= 1716) {
        const auto& words = type.title;
        for (int i = 0; i < (int)words.letters.size(); i++) {
            float settle = 1 - easeOut(1716.f + .18f * i, 1748.f + .18f * i, frame);
            float x = 960 + (i - 12) * (-1.97f * settle);
            float y = 537 + words.cap * .5f + 3.86f * settle;
            float a = sm(1715.f + .044f * i, 1719.f + .044f * i, frame);
            V color = i == (int)words.letters.size() - 1 ? V{1, .671f, .326f} : V{.938f, .953f, .963f};
            words.letters[i].draw(*this, x, y, color * a);
        }
        return;
    }
    if (frame >= 1703) return;
    const auto& line = type.terminal;
    const int onset[] = {1630, 1634, 1636, 1639, 1642, 1646, 1650, 1656, 1659, 1663, 1665, 1668, 1674};
    float advance = -line.width * .5f;
    float travel = ez(1617, 1636, frame);
    float left = 960 + (line.width * .5f) * (1 - travel);
    for (int i = 0; i < 13; i++) {
        if (frame < onset[i]) break;
        auto& letter = line.letters[i];
        float age = frame - onset[i];
        float intensity = .79f + .21f * sm(-.11f, 1.177f, age);
        letter.draw(*this, left, 539 + line.cap * .5f + 1.17f * sm(2, 0, age),
                    V{.914f, .943f, .949f} * intensity);
        advance = letter.caret;
    }
    bool visible = frame < 1601 || (frame >= 1611 && frame < 1682) || frame >= 1694;
    if (visible) {
        float x = (left + advance) * k;
        float r = k * (frame < 1629 ? 1.91f : 1.47f);
        float middle = h * .5f;
        for (int j = max(0, int(middle - 30 * k)); j < min(h, int(middle + 30 * k + 1)); j++)
            for (int i = max(0, int(x - 4 * k - 1)); i < min(w, int(x + 4 * k + 2)); i++) {
                float a = sat(r + .5f - abs(i + .5f - x)) * sat(26.5f * k + .5f - abs(j + .5f - middle));
                at(i, j) = mix(at(i, j), V{.913f, .966f, .978f}, a);
            }
    }
}
