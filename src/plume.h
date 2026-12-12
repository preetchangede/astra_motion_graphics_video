#pragma once
#include "basin.h"
namespace valley {
// A quarter-metre lattice stores extinction and the light scattered by the
// body of the plume. Sun transmittance is integrated in light order. The
// camera march can then be reused under fine silhouettes of the foreground.
struct Volume {
    static constexpr int w = 208, d = 164, h = 220;
    static constexpr float pitch = .25f;
    const V lower{-39, -.5f, -18};
    struct Voxel {
        float extinction = 0, light = 0, flame = 0;
    };
    vector<Voxel> data;
    int id(int x, int y, int z) const { return x + z * w + y * w * d; }
    // Integrating a sheet from negative X and Z allows each voxel to use
    // just one interpolated predecessor toward the light.
    explicit Volume(float dt) : data(w * d * h) {
#pragma omp parallel for schedule(dynamic, 3)
        for (int y = 0; y < h; y++) {
            float alt = lower.y + pitch * y;
            float radius = 1.383f + .211f * alt;
            float fade = sm(54, 34, alt);
            float advect = alt - dt * 4.156f;
            float east = -alt * (.139f + sm(4.f, 37.f, alt) * .527f) +
                         radius * (.194f * sinf(advect * .228f) + .061f * sinf(advect * .619f));
            float north = (.056f + .074f * sinf(advect * .193f + .65f)) * alt;
            float d0 = gl((alt - 4.6f) / 10.34f);
            for (int z = 0; z < d; z++) {
                float pz = lower.z + pitch * z;
                float dz = (pz - north) / radius;
                if (abs(dz) > 1.791f) continue;
                int left = max(0, int((east - lower.x - radius * 1.794f) / pitch));
                int right = min(w, int((east - lower.x + radius * 1.794f) / pitch) + 2);
                for (int x = left; x < right; x++) {
                    float px = lower.x + pitch * x;
                    float dx = (px - east) / radius;
                    float r2 = dx * dx + dz * dz;
                    if (r2 > 3.15f) continue;
                    V a = V{px + .384f * dt, advect, pz - .161f * dt} * .201f + V{34, 95, 17};
                    float swirl = fb(a, 3);
                    float v = fb(a + V{3.37f, -11, 21.56f}, 3);
                    V uv = a + V{swirl, .42f * swirl + .491f * v, v} * .792f;
                    float fine = fb(uv * 2.171f, 4) + .201f * noise(uv * 6.75f);
                    float lobe = .84f - sq(dx + .758f * swirl) - sq(dz + .691f * v);
                    float cloud = lobe + .661f * fine + .526f * swirl + .323f * v;
                    float mass = sq(sat(cloud * 1.37f)) * (.854f + .62f * fine + .351f * swirl);
                    float f = mass * (.129f + .367f * d0) * fade;
                    f *= sm(3.15f, 2.17f, r2) * sm(0, .991f, min(float(x), float(z)) * .11f);
                    f *= sm(0, .997f, min(float(w - x), float(d - z)) * .11f);
                    float fire = 0;
                    if (alt < 9) {
                        V hot = V{px * 1.846f, (alt - dt * 4.214f) * .473f, pz * 1.64f};
                        float wave = fb(hot, 4);
                        float k =
                            .601f - .172f * alt - .379f * r2 + 1.19f * wave + .446f * fine + .229f * v;
                        fire = sq(sm(-.013f, .85f, k)) * sm(9, 5, alt);
                        f += fire * .584f;
                    }
                    auto& o = data[id(x, y, z)];
                    o.extinction = max(0.f, f);
                    o.flame = fire;
                }
            }
        }
        float m = -1 / sunlight.x;
        float a = -sunlight.z * m, b = sunlight.y * m;
        for (int y = h - 2; y >= 0; y--) {
            for (int z = 1; z < d; z++)
                for (int x = 1; x < w; x++) {
                    Voxel* q = &data[id(x, y, z)];
                    auto r = q - 1;
                    float parent =
                        mix(mix(r[0].light, r[-w].light, a), mix(r[w * d].light, r[w * d - w].light, a), b);
                    q->light = parent + q->extinction * pitch * m;
                }
        }
    }
    struct Sheet {
        V light;
        float opacity = 0, depth = 0;
    };
    Sheet along(V o, V n, float offset, float flicker) const {
        Sheet out;
        V inv = {1 / n.x, 1 / n.y, 1 / n.z};
        V m = (lower - o) * inv;
        V u = (lower + V{w - 1.01f, h - 1.01f, d - 1.01f} * pitch - o) * inv;
        float a = max(0.f, max(max(min(m.x, u.x), min(m.y, u.y)), min(m.z, u.z)));
        float b = min(min(max(m.x, u.x), max(m.y, u.y)), max(m.z, u.z));
        if (b <= a) return out;
        float step = .351f;
        V p = (o - lower + n * (a + offset * step)) / pitch;
        V ds = n * (step / pitch);
        float kf = .413f + .692f * pow4(sat(dot(n, sunlight)));
        for (float r = a + offset * step; r < b; r += step, p += ds) {
            int x = clamp(int(p.x), 0, w - 2), y = clamp(int(p.y), 0, h - 2), z = clamp(int(p.z), 0, d - 2);
            auto q = data.data() + id(x, y, z);
            if (q->extinction + q[1].extinction + q[w].extinction + q[w * d].extinction < .00011f) continue;
            float dx = p.x - x, dz = p.z - z, dy = p.y - y;
            auto load = [&](float Voxel::* member) {
                auto row = [&](const Voxel* ptr) {
                    return mix(mix(ptr[0].*member, ptr[1].*member, dx),
                               mix(ptr[w].*member, ptr[w + 1].*member, dx), dz);
                };
                return mix(row(q), row(q + w * d), dy);
            };
            float density = load(&Voxel::extinction);
            if (density < .0005f) continue;
            float light = load(&Voxel::light);
            float flame = load(&Voxel::flame);
            float du = (1 - expf(-density * step)) * (1 - out.opacity);
            out.opacity += du;
            out.depth += du * r;
            float y0 = lower.y + p.y * pitch;
            float sky = sm(2, 24, y0);
            V diffuse = mix(V{.012f, .016f, .021f}, V{.047f, .061f, .096f}, sky);
            V sunlight = V{1.067f, .823f, .557f} * (kf * expf(-light * 1.716f) * (.067f + .865f * sky));
            V bounce = V{1.27f, .201f, .022f} * (flicker * expf(-.545f * y0));
            bounce += mix(V{3.671f, .277f, .006f}, V{10.4f, 3.297f, .423f}, flame) * (flame * flicker);
            out.light += (diffuse + sunlight + bounce) * du;
            if (out.opacity > .997f) break;
        }
        if (out.opacity > 0) out.depth /= out.opacity;
        return out;
    }
};
inline void wildfire(Plate& p, const Stage& s) {
    float t = s.t;
    float dt = t - 138.f;
    float flicker = 1.03f + noise(4.11f * dt, 17) * .237f + noise(dt * 10.817f, 8) * .121f;
    V light = s.aux[0] - Y * 11.1f;
    const Volume smoke(dt);
    int w = min(768, p.w), h = w * 9 / 16;
    Grid<V> air(w, h);
    Grid<float> depth(w, h), opacity(w, h);
    float tick = s.param[24] / s.param[25];
#pragma omp parallel for schedule(dynamic, 3)
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            V n = s.cam.dir((i + .5f - w * .5f) / h, (h * .5f - .5f - j) / h);
            auto a = smoke.along(s.cam.eye - light, n, fract(.731f * tick + randf(i + 1779 * j)), flicker);
            air.at(i, j) = a.light;
            depth.at(i, j) = a.depth * dot(n, s.cam.front) * a.opacity;
            opacity.at(i, j) = a.opacity;
        }
    float scale = sm(138, 138.394f, t);
#pragma omp parallel for schedule(static)
    for (int j = 0; j < p.h; j++)
        for (int i = 0; i < p.w; i++) {
            float x = (i + .5f) * w / p.w - .5f, y = (j + .5f) * h / p.h - .5f;
            float z = p.z.at(i, j);
            float u = opacity.get(x, y);
            V& c = p.at(i, j);
            if (u > .00012f) {
                float distance = depth.get(x, y) / u;
                float vis = sm(-3.56f, 1.79f, z - distance) * scale;
                c = c * (1 - u * vis) + air.get(x, y) * vis;
            }
            if (abs(s.cam.focus - z) < 22.f) {
                V pt = s.cam.eye - light +
                       (s.cam.front + (s.cam.right * ((i + .5f - p.w * .5f) / p.h) +
                                       s.cam.up * ((p.h * .5f - j - .5f) / p.h)) /
                                          s.cam.focal) *
                           z;
                float f = gl((pt - Y * 2.92f).len() * .212f) * flicker;
                c += V{.769f, .12f, .022f} * (f * scale * (.203f + 1.221f * root(c.lum())) *
                                              (1 + .51f * noise(pt.x * 1.93f, pt.z * 1.39f)));
            }
        }
    // Buoyant cinders. The same easing is used by the crackle envelope.
    RNG r{314};
    for (int a = 0; a < 261; a++) {
        float speed = r.range(.221f, .7f);
        float u = fract(dt * speed + r.f());
        float size = r.range(.188f, 1.86f);
        float turn = r.f() * tau;
        float y = u * r.range(4, 18);
        V pt = light + Y * (y + 1.1f) + xz(turn + u * 1.811f, size * (1 + u * 1.31f));
        pt.x += sinf(2.13f * u + turn) * u - .071f * y - .012f * sq(y);
        pt.z += sinf(6.942f * u + turn) * .584f;
        float bright = r.range(.016f, 1.067f) * wave(.04f, .21f, .383f, 1, u);
        V c = V{2.21f, .613f, .078f} * (bright * scale);
        V pr = p.project(s.cam, pt);
        float radius = clamp(36.f / s.param[0], .32f, 1.04f) * r.range(.64f, 1.44f);
        if (pr.z > p.z.edge(int(pr.x), int(pr.y)) || pr.z < 0) continue;
        p.disk(pr, radius, c);
        p.disk(pr, 3.42f * radius, c * .113f);
        p.line(pr, p.project(s.cam, pt + V{-.04f, .163f, 0}), c, .32f * radius);
    }
}
} // namespace valley
