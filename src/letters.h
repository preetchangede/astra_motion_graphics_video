#pragma once
#include "font.h"
void Plate::type(const Stage& s) {
    float t = s.t;
    if (t < 4.5f) titles::signal(*this, s, false);
    if (t > 148.3f && t < 151.5f) titles::signal(*this, s, true);
    if (t >= 151.5f) {
        float q = ez(151.52f, 154.06f, t);
        auto& r = titles::text(2);
        int n = int(r.letters.size());
        for (int i = 0; i < n; i++) {
            float fade = sm(151.59f + i * .012f, 152.12f + i * .012f, t) * sm(155.75f, 155.05f, t);
            V ink = i == n - 1 ? V{1.7f, .62f, .089f} : V{.96f, 1, 1.09f};
            r.letters[i].draw(*this, 960 + (i - float(n - 1) * .5f) * mix(-1.49f, .5f, q),
                              538 + r.cap * .5f + (1 - q) * 4, ink * fade);
        }
    }
}
