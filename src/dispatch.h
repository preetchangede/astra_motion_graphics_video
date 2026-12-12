#pragma once
#include "anomaly.h"

namespace valley {
// Compress the last frame of forest to a bearing. Every point has a
// radiance and a distance from the picture. The same points are read
// along the outgoing line, in order of distance from the hot spot.
static constexpr float hold = 144.33333f;
inline void dispatch(Plate& p, const Stage& s) {
    float t = s.t;
    const V end = V{.5f * p.w - .5f, .5f * p.h - .5f, 1};
    V match = end;
    if (t < 145.596f) {
        static const Plate still = [&]() {
            Plate exposed(p.w, p.h);
            Stage pose(hold, p.w, s.quality, s.device);
            pose.param[25] = 1;
            camera(pose);
            plate(exposed, pose);
            wildfire(exposed, pose);
            return exposed;
        }();
        const Plate& src = t < hold ? p : still;
        const Reserve& m = reserve(s);
        const auto pose = trajectory(min(hold, t), m.fireY);
        Camera cam;
        cam.aim(pose.eye, pose.aim, pose.h, pose.roll);
        const V spark = p.project(cam, pose.hot - Y * 8.9f);
        float align = ez(143.991f, 145.16f, t);
        match = mix(spark, end, align);
        match.z = 1;
        float fade = sm(143.748f, 144.287f, t);
        const float speed = .031f + sm(144.174f, 145.41f, t) * .969f;
        int gap = p.w > 1320 ? 3 : p.w > 800 ? 2 : 1;
        Grid<V> dots(p.w, p.h);
        auto point = [&](float x, float y, V col) {
            if (x < 0 || y < 0 || x >= p.w - 1 || y >= p.h - 1) return;
            int i = x, j = y;
            float a = x - i, b = y - j;
            V* out = &dots.at(i, j);
            out[0] += col * ((1 - a) * (1 - b));
            out[1] += col * (a * (1 - b));
            out[p.w] += col * ((1 - a) * b);
            out[p.w + 1] += col * (a * b);
        };
        for (int j = 0; j < p.h; j += gap) {
            float v = (j - spark.y) / p.h;
            float row = randf(j * 1523 + 3869);
            float band = randf(j / gap / 6 * 3467 + 125);
            float freq = 2.183f + band * 1.811f;
            float phase = 2.05f * v + .723f * band + .14f * row;
            for (int i = 0; i < p.w; i += gap) {
                U id = i + 6451 * j;
                float u = (i - spark.x) / p.h;
                float grain = randf(id), seed = randf(id + 101);
                float z = src.z.at(i, j) / cam.focus;
                V base = src.at(i, j);
                float depth = sm(.34f, 1.831f, z);
                float start = 143.711f + .42f * depth + .183f * band + .054f * grain - .052f * abs(u);
                float x = ez(start + .364f, start + 1.211f, t);
                float y = ez(start, start + .977f, t);
                float draw = sm(start - .034f, start + .24f, t);
                float amplitude = sinf(pi * y);
                float arc = sinf((u * freq + phase - speed * .321f) * pi);
                float wave = cosf((u * .711f + .492f * v + speed) * tau);
                float ribbon = amplitude * ((.115f + .017f * row) * arc + .053f * wave);
                float squeeze = 1 - x;
                float oval = 1 - y;
                float a = (.058f * amplitude + .022f * sinf(pi * x)) * arc;
                float step = .003f * (grain - .5f) * draw;
                float px = u * (squeeze + a) + step * (1 - x) + .062f * v * amplitude;
                float py = v * oval + ribbon + step * oval;
                float l = base.lum();
                V c = mix(base, V{.521f, .821f, 1.176f} * l, draw * .873f);
                c += V{.021f, .037f, .048f} * (draw * (.443f + seed));
                c = mix(c, V{1.463f, .772f, .301f} * (l + .037f), sm(.04f, .926f, x));
                if (base.x > 1.2f && base.z < .26f) c = base * .75f;
                float intensity = draw * (1.41f * seed + .44f) * (.29f + .91f * row + .34f * band);
                float power = sqrtf(max(0.f, squeeze * oval)) + .41f * oval + .073f * squeeze;
                c *= intensity * gap * gap * power;
                if (c.top() < .001f) continue;
                point(match.x + p.h * px, match.y + p.h * py, c);
            }
        }
#pragma omp parallel for schedule(static)
        for (int j = 0; j < p.h; j++)
            for (int i = 0; i < p.w; i++) {
                float lines = 1 - .43f * fade * (j % 3 == 0);
                V c = src.at(i, j);
                V data = dots.at(i, j);
                p.at(i, j) = c * ((1 - fade) * lines) + data;
            }
    }
    float up = sm(144.06f, 144.721f, t);
    float damp = sm(148.268f, 148.079f, t);
    float pin = hit(t, 145.375f, .217f) + .351f * hit(t, 146.584f, .22f);
    float exposure = up * damp;
    float close = ez(147.514f, 148.173f, t);
    float illum = (.935f + pin + .151f * cosf(4.392f * (t - 145.31f))) * exposure;
    V amber = V{2.587f, .732f, .079f} * illum;
    V dot = mix(amber, V{1.021f, 1.032f, 1.144f} * exposure, close);
    float r = 7.37f + 3.64f * hit(t, 145.36f, .273f);
    p.disk(match, 96, amber * (.0563f * (1 - close)));
    p.disk(match, 26, amber * (.205f * (1 - close)));
    p.disk(match, r, dot * (1 - close), .12f);
    p.line(match - Y * (26.54f * p.k * close), match + Y * (26.54f * p.k * close), dot * close, 3.08f);
    float focus = wave(144.691f, 145.431f, 147.425f, 148.062f, t);
    float size = mix(111, 33, ez(144.712f, 145.554f, t));
    brackets(p, match, size, 9.4f, V{1.037f, .685f, .333f} * focus, 1.052f);
    // A two-line packet. Keep the centre clear for the return of the caret.
    float a = wave(145.206f, 145.63f, 147.52f, 147.977f, t);
    float b = wave(145.39f, 145.822f, 147.571f, 148.083f, t);
    titles::write(p, 20, 960, 443 + (1 - a) * 7, V{1.192f, .646f, .237f} * a, 1.183f, 0, 1.574f);
    titles::write(p, 21, 960, 640 - (1 - b) * 6, V{.787f, .874f, 1.036f} * b, 1.29f, 0, .381f);
}
} // namespace valley
