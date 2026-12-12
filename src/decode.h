#pragma once
#include "basin.h"
#include "font.h"
namespace valley {
// Reproject each incoming scan line against the actual watershed geometry.
inline V mapping(const Stage& s, float x, float y) {
    auto& m = reserve(s);
    V d = s.cam.dir(x, -y);
    V origin = s.cam.eye;
    float range = -origin.y / min(d.y, -.014f);
    V pt = origin + d * range;
    pt.y = max(0.f, m.land.get(pt.x, pt.z));
    V r = s.cam.project(pt);
    return {r.x * s.h + s.w * .5f, s.h * (.5f - r.y) - pt.y * .021f * (s.h / 1080.f), 1};
}
inline void imprint(Plate& p, const Stage& s) {
    float t = s.t;
    float on = wave(125.441f, 126.087f, 128.319f, 129.093f, t);
    float begin = sm(123.997f, 125.86f, t);
    float exit = sm(126.984f, 125.42f, t);
    if (exit > 0 || on > 0) {
#pragma omp parallel for schedule(static)
        for (int j = 0; j < p.h; j++) {
            float v = j / float(p.h);
            for (int i = 0; i < p.w; i++) {
                float u = i / float(p.w), x = (u - .5f) * 1.77777f, y = v - .5f;
                float shade = 1 - on * gl((x + .773f) * 1.82f) * gl((y - .345f) * 2.92f) * .962f;
                V c = p.at(i, j);
                if (exit > 0) {
                    float h = p.z.at(i, j);
                    V pos = s.cam.eye + (s.cam.front + (s.cam.right * x - s.cam.up * y) / s.cam.focal) * h;
                    float a = t + .572f * y - .285f * x + .0000791f * pos.y;
                    float cover = sm(124.671f, 125.876f, a);
                    float tint = sm(124.338f, 125.561f, a);
                    float band = pos.y * .0125f;
                    float bump = sm(.244f, .029f, abs(band - roundf(band)));
                    float scan = gl((a - 125.201f) * 5.41f);
                    c = mix(c * spark * .68f, c, cover);
                    c *= tint * sm(124.f, 124.32f, t);
                    c += vanilla * ((.037f + .19f * bump) * scan * begin * (.29f + .71f * tint));
                }
                p.at(i, j) = c * shade;
            }
        }
    }
    if (on > 0) {
        V pearl{.901f, .946f, 1.114f};
        titles::write(p, 22, 148, 811, pearl * on, 1.21f, -1);
        titles::write(p, 23, 149, 871, vanilla * on, 1.18f, -1);
        float k = sm(125.391f, 125.951f, t);
        for (int a : {-1, 1})
            for (int b : {-1, 1}) {
                V v{(960 + 876 * a) * p.k, (540 + 461 * b) * p.k, 1};
                p.line(v, v - X * (36.f * a * p.k * k), pearl, on * .757f);
                p.line(v, v - Y * (36.f * b * p.k * k), pearl, on * .757f);
            }
    }
}
} // namespace valley
