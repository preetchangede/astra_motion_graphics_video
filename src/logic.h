#pragma once
#include "stage.h"
namespace siliconprint {
constexpr float magnification = 16000;
constexpr float top = 1.963f;
struct Atlas {
    vector<Grid<V>> mip;
    Atlas(RTCDevice dev) {
        // Ray trace one period of the wiring forest into a floating-point
        // reflectance cache. Build the entire mip pyramid in linear light.
        Stage s(30.499f, 768, 1, dev);
        s.fab();
        s.light.turn = ry(s.light.rotate);
        s.commit();
        s.light.haze = 0;
        s.cam.aperture = 0;
        const int n = 768;
        mip.emplace_back(n, n);
#pragma omp parallel for schedule(dynamic, 4)
        for (int j = 0; j < n; j++)
            for (int i = 0; i < n; i++) {
                float x = (float(i + .5f) / n - .5f) * lab::pitch * 6;
                float z = (float(j + .5f) / n - .5f) * lab::period * 6;
                float depth;
                V c = s.trace({x, 5, z}, -Y, depth);
                mip[0].at(i, j) = c;
            }
        for (int size = n / 2; size >= 3; size /= 2) {
            mip.emplace_back(size, size);
            mip.back().down(mip[mip.size() - 2]);
        }
    }
    V sample(float u, float v, int level) const {
        const Grid<V>& grid = mip[level];
        return grid.get(u * (grid.w - 1), v * (grid.h - 1));
    }
    V at(float x, float y, float lod) const {
        float u = fract(x / (6 * lab::pitch) + .5f), v = fract(y / (6 * lab::period) + .5f);
        lod = clamp(lod, 0.f, 7.999f);
        int level = int(lod);
        return mix(sample(u, v, level), sample(u, v, level + 1), lod - level);
    }
};
inline const Atlas& atlas(RTCDevice dev) {
    static const Atlas stored(dev);
    return stored;
}
void reprint(Plate& p, const Stage& s) {
    // At the end of the ascent, the elevation of the conductors goes
    // optically flat. Relight the same geometry as a wafer-wide texture.
    if (s.t < 29.83f || s.t >= 30.5f) return;
    const auto& a = atlas(s.device);
    float e = sm(29.83f, 30.397f, s.t);
    float area = (s.cam.eye.y - top) / s.cam.focal;
    float lod = log2f(area / p.h * 71.1f);
#pragma omp parallel for
    for (int j = 0; j < p.h; j++)
        for (int i = 0; i < p.w; i++) {
            V d = s.cam.dir((i + .5f - p.w * .5f) / p.h, (p.h * .5f - j - .5f) / p.h);
            V q = s.cam.eye + d * ((top - s.cam.eye.y) / d.y);
            float loc = sm(-.47f, .42f, (e - .5f) * 1.44f + .52f * (i / float(p.w) - .5f));
            V c = a.at(q.x, q.z, lod);
            float glint = gl(((e - .5f) * 1.44f + .52f * (i / float(p.w) - .5f)) / .09f);
            p.at(i, j) = mix(p.at(i, j), c, loc) + cyan * (glint * .209f);
        }
}
inline float border(float u) {
    return abs(fract(u + .5f) - .5f);
}
inline float gridline(float u, float edge, float pixels) {
    return sm(edge + .47f / pixels, edge - .47f / pixels, border(u)) * sm(1.f, 4.f, pixels);
}
// Begin with one lane at micron scale. The visible unit becomes a bank,
// a logic tile, then a compute cluster as the camera travels outwards.
V mask(const Stage& s, V p, float pixels) {
    float x = p.x, z = p.z;
    float a = x * 15.15f + .5f, b = z * 16.67f + .5f;
    float u = x * magnification, v = z * magnification;
    V tile;
    if (pixels > 3800) {
        float lod = log2f(magnification * 72 / pixels);
        tile = atlas(s.device).at(u, v, lod);
    }
    float gap = gridline(u / 79, .028f, pixels * .005f) + gridline(v / 64, .028f, pixels * .004f);
    float site = randf(int(floorf(u / 79)) + 1443 * int(floorf(v / 64)));
    float micro = sm(.0041f, .165f, 1540.f / pixels);
    float tone = .28f + .62f * site;
    V sub = V{.031f, .049f, .061f} * tone + V{.056f, .123f, .17f} * (.24f + .51f * site);
    V echo = V{.29f, .14f, .057f} * (.52f + .38f * site);
    sub = mix(sub, echo, sm(.47f, .8f, site));
    float busx = gridline(a * 5, .036f, pixels * .0132f), busz = gridline(b * 7, .043f, pixels * .00857f);
    float row = gridline(b * 23, .127f, pixels * .0026f);
    float bus = gridline(u / 4.21f, .142f, pixels * .000263f);
    float rowbit = gridline(v / 3.352f, .164f, pixels * .00021f);
    float tooth = gridline(v / 12.8f, .082f, pixels * .0008f);
    float via = gridline(u / 11.2857f, .15f, pixels * .000705f) * tooth;
    float mux = gridline(u / 19.75f, .071f, pixels * .00123f);
    float power = gridline(u / 1.98f, .097f, pixels * .00012375f) * gridline(v / 32, .133f, pixels * .002f);
    float cutout = gridline(v / 16, .283f, pixels * .001f);
    sub *= .41f + .39f * bus + .44f * rowbit + .31f * mux + .56f * cutout;
    V small = mix(sub, V{.011f, .015f, .018f}, sat(.92f * gap));
    small += frost * (.045f * busx + .026f * busz + .058f * tooth + .196f * via + .164f * power);
    small += V{.21f, .061f, .017f} * (mux * cutout);
    small += V{.017f, .07f, .124f} * (bus * tooth);
    float active = sm(2.f, 31.f, pixels * .0045f);
    V color = mix(tile, small, micro);
    int i = int(floorf(a)), j = int(floorf(b));
    float bank = randf(U(i + 41 * j + 564)), selector = randf(U(i * 33 + j + 1314));
    float px = pixels * .06f;
    float sliver = gridline(fract(a) * 9, .24f, px / 9);
    float edge = gridline(a, .031f, px) + gridline(b, .052f, px);
    float borderMask = gridline(a * 2, .018f, px * .5f) + gridline(b * 2, .021f, px * .5f);
    float bitline = gridline(a * 34, .12f, px / 34);
    float word = gridline(b * 4, .106f, px / 4);
    float cols = gridline(a * 4, .103f, px / 4);
    float inside = 1 - sat(edge);
    V copperMix = {.495f, .276f, .099f};
    float memory = selector > .65f ? 1.f : 0.f;
    float luminous =
        (.19f + .59f * bank) * (.43f + .43f * word + .36f * sliver + row * .28f + bitline * .21f);
    V units = mix(frost, copperMix, .2f + .62f * bank) * (luminous * .27f);
    units += mix(V{.058f, .135f, .24f}, V{.169f, .045f, .027f}, memory) * (.29f + .76f * cols);
    units *= inside * (1 - .72f * sat(borderMask));
    units += mix(copperMix, cyan, selector) * (.107f * borderMask + .044f * edge + .079f * busx);
    V compound = mix(units, small, .46f * active);
    float thick = gridline(a / 4 + .375f, .013f, px * 4) + gridline(b / 4 + .375f, .015f, px * 4);
    compound *= 1 - .83f * sat(thick);
    compound += frost * (.113f * gridline((a - .5f) / 4, .006f, px * 4));
    float switcher = sm(34800.f, 1560.f, pixels);
    color = mix(color, compound, switcher);
    float rail = abs(x);
    float core = sm(.058f, .049f, rail);
    float rims = sm(.474f, .489f, abs(z)) + .91f * sm(.559f, .58f, rail);
    float peripheral = sat(rims + core);
    V pads = copperMix * (.138f + .167f * gridline(b * 3, .28f, px / 3));
    V cache = frost * ((.061f + .085f * word) * (.48f + .52f * cols));
    float line = gridline(x * 84, .224f, pixels / 84);
    cache += mix(cyan, frost, .62f) * (.076f * line);
    cache += cyan * (gridline(b * .59f, .023f, px * 1.69f) * .157f);
    float big = sm(23000.f, 2200.f, pixels);
    color = mix(color, mix(pads, cache, core), peripheral * big);
    float gleam = gl((rail - .055f) * 447) * big;
    float phase = s.t * 2.26f - 5.72f * x + 3.58f * z;
    float sweep =
        wave(31.26f, 31.77f, 32.34f, 33.1f, s.t) * g((x + z * .45f + 1.18f - (s.t - 31.44f) * 2.91f) * 7);
    float ping = gl((s.t - 34.527f - .34f * root(x * x + z * z)) * 18);
    float ray = big * (gleam * .64f + .8f * sweep + .86f * ping);
    color += cyan * (ray * (.21f + .46f * bank));
    V iri = {.54f + .43f * cosf(phase), .59f + .41f * cosf(phase + 1.72f),
             .71f + .29f * cosf(phase + 3.3f)};
    float bevel = gl((x + .65f * z - 1.21f * sinf(tau * (s.t - 32.54f) * .41f)) * 29);
    float filigree = gridline(a / 4 + .413f, .0034f, px * 4) + gridline(b / 4 + .386f, .009f, px * 4);
    color += big * (V{.86f, .69f, .396f} * (.263f * filigree) +
                    frost * (.029f * word * cols + .043f * line * .92f * edge));
    color *= 1 - .43f * sat(thick);
    V c = mix(color, color * iri * 1.01f, big) + frost * (bevel * .419f * big);
    if (s.t > 30.525f && s.t < 31.62f) {
        float dt = s.t - 31.04f;
        // A timed line of energized wordlines follows the same exponential
        // rate of travel as the lens, crossing three different dot pitches.
        float q = expf(-7.86f * dt) * 34.3f;
        float r = (abs(x) * .78f + abs(z) * 1.17f) * q;
        float trace = gl((r - .27f - .58f * dt) * 19) + .34f * gl((r - .45f - .72f * dt) * 30);
        float ridges = .64f * gridline(u / 19.75f, .161f, pixels * .00123f) +
                       .26f * gridline(v / 15.83f, .19f, pixels * .001f);
        float lit = trace * (.09f + .89f * sq(site) + .68f * ridges + .41f * rowbit);
        float splay = gl((x * q - .34f * dt - .057f) * 54) * (.146f + .39f * site);
        float energy = wave(30.525f, 30.876f, 31.265f, 31.62f, s.t);
        c += mix(cyan, warm, .19f) * ((lit * 1.29f + splay) * energy);
    }
    return c;
}
} // namespace siliconprint
