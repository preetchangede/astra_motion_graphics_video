#pragma once
#include "math.h"
namespace atlas {
using byte8 = unsigned char;
template <int size, int components> struct Tex {
    vector<byte8> tex[6];
    void load(FILE* f) {
        for (int i = 0; i < 6; i++) {
            auto& v = tex[i];
            v.resize((size >> i) * (size >> (i + 1)) * components);
            if (fread(v.data(), 1, v.size(), f) != v.size()) abort();
        }
    }
    void sample(float x, float y, int level, float* p) const {
        int w = size >> level;
        x = x * w - .5f;
        y = clamp(y * w * .5f - .5f, 0.f, w * .5f - 1.001f);
        int i = floorf(x), j = y;
        float a = x - i, b = y - j;
        const auto m = tex[level].data() + components * j * w;
        auto l = m + components * (i & (w - 1)), r = m + components * ((i + 1) & (w - 1));
        for (int c = 0; c < components; c++) {
            int h = c + w * components;
            p[c] = mix(mix(float(l[c]), float(r[c]), a), mix(float(l[h]), float(r[h]), a), b) * (1.f / 255);
        }
    }
};
struct Atlas {
    Tex<4096, 4> albedo;
    Tex<4096, 2> glow;
    Tex<8192, 1> weather;
    Atlas() {
        auto f = fopen("build/globe.bin", "rb");
        if (!f) {
            fprintf(stderr, "Missing globe.bin. Run make atlas.\n");
            abort();
        }
        albedo.load(f);
        glow.load(f);
        weather.load(f);
        fclose(f);
    }
    float cloud(float x, float y, int level) const {
        float c;
        weather.sample(x, y, level, &c);
        return c;
    }
};
inline float longitude(V a) {
    return .5f + atan2f(a.x, a.z) * (1 / tau);
}
inline float latitude(V a) {
    return .5f - asinf(clamp(a.y, -1.f, 1.f)) * (1 / pi);
}
} // namespace atlas
struct Planet {
    // Unit sphere, view fixed to +Z. The optic axis can move independently of attitude.
    bool active = false;
    float focal = 1, distance = 1, shell = 1, light = 1, tint = 0, stars = 0, flash = 0, starRoll = 0;
    V sun{};
    Rot view{}, geo{};
    float footprint = .001f;
    V flame{1, .767f, .49f};
    void set(int w, float f, float d, float tilt, float roll, float meridian, float lat, float north,
             V key) {
        active = true;
        focal = f;
        distance = d;
        view = rx(tilt) * rz(-roll);
        geo = ry(meridian) * rx(-lat) * rz(north);
        sun = norm(key);
        footprint = 1.f / (f * w * 9 / 16.f);
    }
    V project(V p) const {
        V d = view.inv() * (p - Z * distance);
        return {d.x * focal / (-d.z), d.y * focal / (-d.z), -d.z};
    }
    V local(V sun) const { return view.inv() * sun; }
    V beam(float x, float y) const { return view * norm(V{x, y, -focal}); }
    V emit(V d, float& occ) const {
        using namespace atlas;
        static const Atlas atlas;
        const float t = -d.z * distance;
        float b2 = distance * distance * (d.x * d.x + d.y * d.y);
        float sd = dot(d, sun);
        V c{.00026f, .00037f, .00075f};
        if (t < 0 || b2 > 1.044f) {
            occ = 1;
            return c;
        }
        bool land = b2 < 1;
        float h = sqrtf(b2) - 1;
        float v = root(1 - b2);
        V p = Z * distance + d * (t - v);
        V n = p;
        float a = dot(n, sun);
        float fwd = pow5(sat(sd));
        float lit = sm(-.154f, .295f, a);
        float air = expf(-max(h, 0.f) * 761);
        float haze = land ? 1 / (1 + 8 * v + 50 * v * v) : 1.f;
        float deep = land ? 1 : expf(-h * 334);
        float band = expf(-sq((h - .0031f) * 346));
        float twilight = gl(a * 11.f);
        float day = sm(-.091f, .102f, a);
        occ = land ? 0 : sat(1 - air * 3);
        float atmosphere = (.224f + .92f * lit + .44f * day + .24f * twilight);
        V scatter = V{.023f, .164f, .512f} * ((haze * (.41f * deep + .45f * air)) * atmosphere);
        scatter += V{.091f, .385f, .81f} * (band * atmosphere * .64f);
        scatter += V{.08f, .2f, .49f} * (expf(-max(h, 0.f) * 123) * haze * atmosphere * .073f);
        scatter += V{.72f, .66f, .51f} * (haze * air * .78f * day * (.6f + fwd));
        scatter += V{1, .177f, .021f} * (twilight * air * haze * (.14f + .85f * fwd));
        scatter += V{.041f, .42f, .42f} * (gl((h - .012f) * 1650) * .032f * (1 - lit));
        scatter += V{1, .62f, .35f} * (fwd * gl(18 * (1 - sd)) * haze * deep * sm(-.16f, .06f, a) * .65f);
        if (!land) return c + scatter * shell;
        V gp = geo * n;
        float tx = longitude(gp), ty = latitude(gp);
        float fx = 655.f * footprint * (t - v) * sqrtf(1.5f / (v + .04f));
        int lod = clamp(int(log2f(max(1.f, fx * .93f))), 0, 4), clod = min(lod + 1, 5);
        if (fx < 1) clod = 0;
        float base[4], aux[2];
        atlas.albedo.sample(tx, ty, lod, base);
        atlas.glow.sample(tx, ty, lod, aux);
        V surf = V{sq(base[0]), sq(base[1]), sq(base[2])};
        float ocean = base[3], em = aux[0], mount = aux[1];
        float daySide = sat(a);
        float diffuse = .006f + 1.04f * daySide + .035f * day;
        float coast = mount * (1 - ocean);
        float wdir = 1 / (v + .069f);
        V cp = gp - (geo * d) * (.0012f * wdir);
        float cx = longitude(cp), cy = latitude(norm(cp));
        float cloud = atlas.cloud(cx, cy, clod);
        // Inverse parallax for projected shadows from clouds.
        V sp = gp + (geo * sun) * (.001f / (daySide + .085f));
        float shadow = atlas.cloud(longitude(sp), latitude(norm(sp)), min(clod + 1, 5));
        float dx = dot(reflect(d, n), sun);
        float sunpath = gl((1 - sat(dx)) * 38.f) + .062f * g((1 - sat(dx)) * 7);
        float lightPath = day * ocean * (.10f + .84f * pow4(1 - v)) * sunpath;
        V sea = surf * V{.91f, 1.f, 1.12f} * (diffuse * (1 + .38f * coast));
        sea += V{.44f, .7f, 1.06f} * ocean * (.002f + .018f * day);
        sea += V{1.f, .81f, .61f} * (lightPath * 2.4f);
        sea *= 1 - .66f * sat(shadow * 1.7f);
        // Amber city cores over a cooler network of smaller settlements
        float f = sm(.085f, -.21f, a);
        if (em > .008f && f > 0) {
            float detail = noise(tx * 36530, ty * 18265), spots = noise(tx * 71502, ty * 35751);
            float b = em, near = 9, second = 9;
            float px = tx * 1867 + detail * .039f, py = ty * 933.5f + spots * .039f;
            int x = floorf(px), y = floorf(py);
            for (int j = -1; j <= 1; j++)
                for (int i = -1; i <= 1; i++) {
                    U seed = hash32(20773 * (x + i) + (y + j));
                    float u = (x + i) + (.1f + .8f * unit(seed)) - px,
                          v = (y + j) + (.1f + .8f * unit(hash32(seed))) - py;
                    float d2 = u * u + v * v;
                    second = min(second, max(d2, near));
                    near = min(near, d2);
                }
            float street = g((second - near) * 48);
            float glimmer = sq(sat(.38f + .88f * detail + .61f * spots));
            float main = sq(b) * (.18f + glimmer * 1.1f);
            float small = gl(near * 120);
            float urban = (.245f * main + (.59f * street + small * 1.6f) * (.15f + 2.2f * glimmer) * b +
                           pow4(glimmer) * sq(b) * .89f);
            float lums = mix(.56f * b * b + .028f * b, urban, sm(.92f, .28f, fx));
            sea += mix(V{1, .271f, .052f}, V{1, .698f, .35f}, sat(b * .53f + detail * .54f)) *
                   (f * lums * 3.25f);
        }
        if (fx < .77f && cloud > .01f) {
            float grain = noise(tx * 32481, ty * 16240) + .47f * noise(tx * 68304, ty * 34152);
            cloud = sat(cloud + (.032f + .145f * cloud) * grain * sm(.69f, .05f, fx));
        }
        float density = sat(cloud * 1.57f);
        float daylight = sat(a + .056f);
        float edge = cloud - atlas.cloud(cx + .00018f, cy + .00032f, min(5, clod + 1));
        float cloudlit = max(.0f, (.55f + .47f * cloud + .69f * edge));
        V whites = mix(V{1.4f, .47f, .14f}, V{1, .97f, .94f}, sm(.015f, .28f, a));
        V mist = whites * (cloudlit * daylight * .84f) +
                 V{.24f, .49f, 1} * ((.044f * day + .022f) * (.36f + cloud));
        sea = mix(sea, mist, density * .98f);
        float extinction = expf(-.052f * wdir);
        V veil = V{.046f, .20f, .56f} * ((1 - extinction) * (.57f + .38f * daySide) * (.124f + .94f * day));
        c += sea * extinction + veil + scatter * shell;
        if (tint > 0)
            c = mix(c,
                    V{.047f, .2f, .33f} * (.035f + (.081f + .38f * c.lum()) * (1 - ocean) + .38f * haze) +
                        sea * f * .64f,
                    tint);
        return c;
    }
};
