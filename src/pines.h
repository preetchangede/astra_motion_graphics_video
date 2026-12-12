#pragma once
#include "relief.h"
#include "descent.h"
#include "stage.h"
#include <memory>
// This scene is constructed once per cut. The draw call sees the same
// forest from the upper atmosphere, the near ridge and the fire line.
namespace valley {
struct Transform {
    V right, up, back, anchor;
};
struct Mountain {
    vector<V> vertices, normals;
    vector<Face> tris;
    void mesh(const Elevation& m, int k) {
        float grid = stride[k];
        vertices.resize(K * K);
        normals.resize(K * K);
        tris.reserve(2 * M * M);
#pragma omp parallel for schedule(static)
        for (int j = 0; j < K; j++) {
            float z = (j - M / 2) * grid;
            for (int i = 0; i < K; i++) {
                float x = (i - M / 2) * grid;
                V p{x, max(0.f, m.data[k][j * K + i].y), z};
                vertices[j * K + i] = p;
                float dx = m.sample(k, x - grid, z) - m.sample(k, x + grid, z);
                float dz = m.sample(k, x, z - grid) - m.sample(k, x, z + grid);
                normals[j * K + i] = norm(V{dx, 2 * grid, dz});
            }
        }
        for (int j = 0; j < M; j++)
            for (int i = 0; i < M; i++) {
                if (k < L - 1 && i >= M * 3 / 8 && i < M * 5 / 8 && j >= M * 3 / 8 && j < M * 5 / 8)
                    continue;
                U a = j * K + i;
                if ((i ^ j) & 1) {
                    tris.push_back({a, a + K + 1, a + 1});
                    tris.push_back({a, a + K, a + K + 1});
                } else {
                    tris.push_back({a, a + K, a + 1});
                    tris.push_back({a + 1, a + K, a + K + 1});
                }
            }
    }
};
inline RTCGeometry mesh(RTCDevice dev, vector<V>& v, vector<Face>& f) {
    RTCGeometry g = rtcNewGeometry(dev, RTC_GEOMETRY_TYPE_TRIANGLE);
    rtcSetSharedGeometryBuffer(g, RTC_BUFFER_TYPE_VERTEX, 0, RTC_FORMAT_FLOAT3, v.data(), 0, sizeof(V),
                               v.size());
    rtcSetSharedGeometryBuffer(g, RTC_BUFFER_TYPE_INDEX, 0, RTC_FORMAT_UINT3, f.data(), 0, sizeof(Face),
                               f.size());
    rtcCommitGeometry(g);
    return g;
}
struct Tree {
    vector<V> vertices;
    vector<Face> triangles;
    vector<float> tones;
    vector<Transform> all;
    RTCScene prototype = nullptr;
    ~Tree() {
        if (prototype) rtcReleaseScene(prototype);
    }
    void tri(V a, V b, V c, float tone) {
        U i = vertices.size();
        vertices.push_back(a);
        vertices.push_back(b);
        vertices.push_back(c);
        triangles.push_back({i, i + 1, i + 2});
        tones.push_back(tone);
    }
    void stem(V a, V b, float r, float r1, float tone, int n = 5) {
        V direction = norm(b - a), side = tangent(direction), up = cross(side, direction);
        for (int j = 0; j < n; j++) {
            float angle = tau * j / n;
            V u = side * cosf(angle) + up * sinf(angle);
            V v = side * cosf(angle + tau / n) + up * sinf(angle + tau / n);
            tri(a + u * r, a + v * r, b + u * r1, tone);
            if (r1 > 0) tri(a + v * r, b + v * r1, b + u * r1, tone);
        }
    }
    // One rank of lateral sprays bends around the central leader. Needles
    // share a patch at distance, while the close trees branch twice more.
    void plume(V a, V b, V side, float thick, float w, float tone, int detail, RNG& rng) {
        V mid = mix(a, b, .46f) + Y * (rng.z() * w * .33f);
        V l = mid - side * w, r = mid + side * w;
        V crest = mid + Y * thick;
        tri(a, l, crest, tone * .831f);
        tri(a, crest, r, tone * .86f);
        tri(l, b, crest, tone);
        tri(crest, b, r, tone * 1.093f);
        if (!detail) return;
        V down = mid - Y * (thick * .46f);
        tri(l, b, down, tone * .648f);
        tri(down, b, r, tone * .716f);
        if (detail > 1) {
            for (int i = 0; i < 5; i++) {
                V k = mix(a, b, .191f + .135f * i);
                V tilt = side * (w * .42f);
                V tip = k + (b - a) * (.28f + .11f * rng.f()) + Y * (thick * rng.z() * 1.6f) +
                        side * (w * rng.z());
                tri(k - tilt, tip, k + tilt, tone * (1 + .29f * rng.z()));
            }
        }
    }
    void grow(int seed, int level) {
        RNG rng{U(481053 + seed * 7381)};
        float sway = rng.z() * .019f;
        float start = rng.range(.11f, .31f);
        float rad = rng.range(.081f, .149f);
        float crown = rng.range(.83f, 1.13f);
        auto stemAt = [=](float x) { return Y * x + Z * (sway * x * x); };
        stem(-Y * .046f, stemAt(.757f), .011f, .0051f, -1, level ? 7 : 4);
        stem(stemAt(.757f), stemAt(1.014f), .0051f, 0, -.69f, 5);
        int ranks = level == 0 ? 9 : level == 1 ? 18 : 32;
        float phi = 0;
        for (int i = 0; i < ranks; i++) {
            float f = i / float(ranks);
            float y = start + (1 - start) * f;
            float envelope = powf(1 - f, crown) * (.775f + .261f * sm(.0f, .21f, f));
            float r = rad * (.052f + envelope) * rng.range(.831f, 1.12f);
            int spokes = level == 0 ? 7 : level == 1 ? 8 : 10;
            phi += 2.399963f + rng.z() * .17f;
            V origin = stemAt(y);
            for (int j = 0; j < spokes; j++) {
                float a = phi + (tau / spokes) * (j + rng.z() * .187f);
                V branch = xz(a), side = cross(Y, branch);
                float length = r * (.964f + .233f * rng.z());
                float slant = .571f * f - .251f + rng.z() * .293f;
                V tip = origin + branch * length + Y * (length * slant);
                float tone = .98f + .38f * rng.z();
                if (!level) {
                    float w = length * .49f;
                    V h = origin + Y * (.094f + .029f * rng.z());
                    tri(origin, tip + side * w, h, tone * .8f);
                    tri(h, tip - side * w, origin, tone * .93f);
                    tri(h, tip + side * w, tip - side * w, tone);
                    continue;
                }
                if (level > 1) stem(origin, tip, .0029f, .0f, -.78f, 4);
                plume(origin, tip, side, .018f + .014f * f, .263f * length + .004f, tone, level - 1, rng);
                int n = level == 1 ? 2 : level == 2 ? 5 : 8;
                for (int h = 0; h < n; h++) {
                    float v = .116f + h * (.783f / n);
                    V at = mix(origin, tip, v);
                    for (int side0 : {1, -1}) {
                        if (rng.f() < .131f) continue;
                        V direction = norm(branch * .595f + side * (side0 * (1 - v * .316f)) +
                                           Y * (.239f + .433f * rng.z() + f * .24f));
                        float radial = (.43f - .236f * v) * length + .0097f;
                        radial *= 1 + .384f * rng.z();
                        V end = at + direction * radial;
                        float thick = .0064f + .012f * rng.f();
                        V lateral = norm(cross(Y, direction));
                        float tint = tone * (.77f + .484f * rng.f());
                        plume(at, end, lateral, thick, .244f * radial, tint, level > 1 ? level - 1 : 0,
                              rng);
                        if (level > 2) {
                            for (int r = 0; r < 6; r++) {
                                V p = mix(at, end, r * .131f);
                                V d = norm(direction + lateral * (rng.z() * 1.37f) +
                                           Y * (rng.z() * .918f + .116f));
                                V w = lateral * .00196f;
                                tri(p - w, p + d * (.0047f + rng.f() * .0136f), p + w,
                                    tint * (.761f + .6f * rng.f()));
                            }
                        }
                    }
                }
            }
        }
    }
    void attach(RTCDevice dev, RTCScene world, U id) {
        if (all.empty()) return;
        prototype = rtcNewScene(dev);
        RTCGeometry g = mesh(dev, vertices, triangles);
        rtcAttachGeometry(prototype, g);
        rtcReleaseGeometry(g);
        rtcCommitScene(prototype);
        RTCGeometry inst = rtcNewGeometry(dev, RTC_GEOMETRY_TYPE_INSTANCE_ARRAY);
        rtcSetGeometryInstancedScene(inst, prototype);
        rtcSetSharedGeometryBuffer(inst, RTC_BUFFER_TYPE_TRANSFORM, 0, RTC_FORMAT_FLOAT3X4_COLUMN_MAJOR,
                                   all.data(), 0, sizeof(Transform), all.size());
        rtcCommitGeometry(inst);
        rtcAttachGeometryByID(world, inst, id);
        rtcReleaseGeometry(inst);
    }
};
constexpr int kinds = 20;
struct Reserve {
    Elevation land;
    Mountain m[L];
    Tree fir[kinds];
    RTCScene world = nullptr;
    float fireY = 300;
    explicit Reserve(RTCDevice dev, bool nearby) {
        double start = omp_get_wtime();
        land.load();
        world = rtcNewScene(dev);
        rtcSetSceneBuildQuality(world, RTC_BUILD_QUALITY_LOW);
        for (int k = 0; k < L; k++) {
            m[k].mesh(land, k);
            RTCGeometry g = mesh(dev, m[k].vertices, m[k].tris);
            rtcAttachGeometryByID(world, g, k);
            rtcReleaseGeometry(g);
        }
        fireY = land.get(0, 0);
        vector<V> corridor;
        for (int i = 0; i <= 86; i++) {
            V p = trajectory(138.59f + .081f * i, fireY).eye;
            corridor.push_back(p);
        }
        for (int i = 0; i < kinds; i++)
            fir[i].grow(i, i / 5);
        RNG rng{9467159};
        U count = 0;
        uint64_t total = 0;
        float gap = 4.917f;
        for (int j = -480; j <= 480; j++) {
            for (int i = -480; i <= 480; i++) {
                float x = gap * (i + .76f * rng.z()), z = gap * (j + .76f * rng.z());
                float r = root(x * x + z * z);
                if (r > 2295 || r < 7) continue;
                auto info = land.ref(x, z);
                if (info.y < 4 || info.y > 1471) continue;
                float hue0 = hue(x, z);
                float fertility =
                    .51f + hue0 * .36f + .22f * info.cover + .3f * noise(x * .0181f, z * .0171f);
                if (rng.f() > fertility * sm(2295, 1697, r)) continue;
                float hei = land.get(x, z);
                float height = rng.range(11.6f, 25.141f) * (.713f + .469f * info.cover + .105f * hue0);
                if (rng.f() < .107f) height *= 1.33f;
                if (hei > 1000) height *= sm(1500, 980, hei);
                if (height < 2) continue;
                int level = r < 164 ? 3 : r < 408 ? 2 : r < 926 ? 1 : 0;
                int kind = 5 * level + min(4, int(5 * rng.f()));
                // Younger growth at the near edge of a small forest clearing.
                float clearing = sm(64, 14, r) * sm(-11, 8, z) * sm(34.f, 11.f, abs(x - .395f * z));
                if (nearby) height *= 1 - .55f * clearing;
                // Limit only the leaders that would intersect the camera crane
                // or its immediate line of sight. The rest remain at full height.
                if (nearby && r < 211.f && z > 0) {
                    for (const V& eye : corridor) {
                        float q = (eye.x * x + eye.z * z) / (sq(eye.x) + sq(eye.z));
                        if (q < 0 || q > 1.281f) continue;
                        float u = clamp(q, 0.f, 1.f);
                        float distance = sq(x - eye.x * u) + sq(z - eye.z * u);
                        if (distance > 361) continue;
                        float band = sm(13, 53, r);
                        float y0 = mix(fireY + 4.6f, eye.y, u) - hei;
                        float allowed = max(5.f, y0 - mix(2.81f, 8.842f, band) * sm(.45f, .99f, u));
                        float mask = sm(mix(63.f, 228.f, band), mix(7.f, 41.f, band), distance);
                        height = min(height, mix(height, allowed, mask));
                    }
                }
                Rot rot = ry(rng.f() * tau) * rz(rng.z() * .053f);
                float wide = rng.range(.77f, 1.193f) * height;
                fir[kind].all.push_back({rot.x * wide, rot.y * height, rot.z * wide, {x, hei - .69f, z}});
                total += fir[kind].triangles.size();
                count++;
            }
        }
        // Saplings amongst the older trees and around the fire break.
        if (nearby)
            for (int i = 0; i < 677; i++) {
                float rr = rng.range(2.41f, 26.f);
                V at = xz(rng.f() * tau, rr);
                at.y = land.get(at.x, at.z) - .12f;
                float h = rng.range(.67f, 3.44f) * sm(1, 7, rr);
                int kind = 5 + int(4.999f * rng.f());
                Rot rot = ry(rng.f() * tau) * rz(rng.z() * .164f);
                float wide = rng.range(.9f, 2.25f) * h;
                fir[kind].all.push_back({rot.x * wide, rot.y * h, rot.z * wide, at});
                total += fir[kind].triangles.size();
                count++;
            }
        for (int i = 0; i < kinds; i++)
            fir[i].attach(dev, world, i + L);
        rtcCommitScene(world);
        fprintf(stderr,
                "Shared valley ready. %u conifers, %.2f billion instanced triangles. %.2f seconds\n", count,
                total * 1.e-9, omp_get_wtime() - start);
        assert(rtcGetDeviceError(dev) == RTC_ERROR_NONE);
    }
    ~Reserve() { rtcReleaseScene(world); }
};
inline const Reserve& reserve(const Stage& s) {
    if (s.t < 134) {
        static const Reserve wide(s.device, false);
        return wide;
    }
    static const Reserve woodland(s.device, true);
    return woodland;
}
} // namespace valley
