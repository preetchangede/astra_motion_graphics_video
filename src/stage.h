#pragma once
#include "planet.h"
#include <embree4/rtcore.h>

enum Kind : unsigned char {
    Metal,
    Black,
    Porcelain,
    Glass,
    Cell,
    Pipe,
    Screen,
    Foil,
    Iris,
    Cooling,
    Aperture,
    FoilBlack,
    Grille,
    Die,
    Board,
    Lane,
    Pad,
    Panel,
    Glow,
    Ghost,
    Carbon,
    Cap,
    Letter,
    Window
};
struct Mat {
    Kind kind = Metal;
    V albedo{.42f, .48f, .56f};
    float rough = .28f;
    float a = 0, b = 0;
};
constexpr Mat steel{Metal, {.59f, .67f, .74f}, .23f}, nickel{Metal, {.43f, .49f, .54f}, .39f},
    chrome{Metal, {.77f, .79f, .84f}, .103f}, graphite{Black, {.092f, .108f, .122f}, .29f},
    obsidian{Black, {.028f, .034f, .042f}, .225f}, oxide{Black, {.045f, .106f, .117f}, .29f},
    ceramic{Porcelain, {.32f, .34f, .35f}, .46f}, copper{Metal, {.82f, .36f, .155f}, .265f},
    brass{Metal, {.92f, .62f, .24f}, .219f}, coal{Carbon, {.02f, .024f, .034f}, .52f};
inline Mat glow(V a) {
    return {Glow, a};
}
struct Vertex {
    V p, n, uv;
};
struct Face {
    U a, b, c;
};
struct Camera {
    V eye{0, 0, 6}, front = -Z, right = X, up = Y;
    float focal = 1.5f, focus = 6, aperture = 0;
    void aim(V p, V look, float height, float roll = 0, V vertical = Y) {
        eye = p;
        focus = (p - look).len();
        front = norm(look - p);
        focal = focus / height;
        V r = norm(cross(front, vertical));
        right = r * cosf(roll) + cross(r, front) * sinf(roll);
        up = cross(right, front);
    }
    V dir(float sx, float sy) const { return norm(front * focal + right * sx + up * sy); }
    V project(V p) const {
        V d = p - eye;
        float z = dot(front, d), q = focal / (z + 1e-16f);
        return {dot(d, right) * q, dot(d, up) * q, z};
    }
};
struct LightRig {
    V ambient{.008f, .012f, .017f}, sky{.02f, .028f, .042f}, key{1, .945f, .88f}, fill{.51f, .68f, .94f};
    V rim{1, .63f, .38f}, low{.13f, .17f, .2f}, fogColor{.006f, .016f, .022f};
    float intensity = 1, rotate = 0, travel = 0, blade = 0, haze = 0;
    float bounce = .62f, shadow = .62f, dark = .12f;
    Rot turn;
};
struct Stage {
    float t;
    int w, h, quality;
    Planet planet;
    Camera cam;
    float space = 0, power = 1;
    V solar = norm(V{-.55f, .81f, .53f}), earthward = -Y;
    LightRig light;
    float exposure = 1, black = 0, bloom = .19f, halation = .09f, grain = 1, ao = 1, contrast = 1;
    float vignette = .42f, dispersion = .24f;
    int chapter = 0;
    float param[32] = {};
    V aux[16] = {};
    vector<Vertex> vertices;
    vector<Face> faces;
    vector<Mat> mats;
    RTCScene scene = nullptr;
    RTCDevice device;
    Rot rot;
    V origin;
    float scale = 1;
    struct Transform {
        Rot r;
        V o;
        float s;
    };
    vector<Transform> state;
    Stage(float time, int width, int quality, RTCDevice dev)
        : t(time), w(width), h(width * 9 / 16), quality(quality), device(dev) {}
    Stage(const Stage&) = delete;
    ~Stage() {
        if (scene) rtcReleaseScene(scene);
    }
    void push(V p = {}, Rot r = {}, float s = 1) {
        state.push_back({rot, origin, scale});
        origin += rot * p * scale;
        rot = rot * r;
        scale *= s;
    }
    void pop() {
        auto a = state.back();
        origin = a.o;
        rot = a.r;
        scale = a.s;
        state.pop_back();
    }
    V world(V p) const { return origin + rot * p * scale; }
    U vert(V p, V n, V uv) {
        vertices.push_back({world(p), rot * n, uv});
        return U(vertices.size() - 1);
    }
    U vert(V p, V n = {}) { return vert(p, n, p); }
    void triangle(U a, U b, U c, Mat m) {
        faces.push_back({a, b, c});
        mats.push_back(m);
    }
    void quad(U a, U b, U c, U d, Mat m) {
        triangle(a, b, c, m);
        triangle(a, c, d, m);
    }
    void tri(V a, V b, V c, Mat m, V n = {}) {
        U i = vert(a, n);
        vert(b, n);
        vert(c, n);
        triangle(i, i + 1, i + 2, m);
    }
    void quad(V a, V b, V c, V d, Mat m, V n = {}) {
        U i = vert(a, n);
        vert(b, n);
        vert(c, n);
        vert(d, n);
        quad(i, i + 1, i + 2, i + 3, m);
    }
    void rect(V pos, V halfx, V halfy, Mat m) {
        quad(pos - halfx - halfy, pos + halfx - halfy, pos + halfx + halfy, pos - halfx + halfy, m,
             norm(cross(halfx, halfy)));
    }
    // Dimension arguments are full widths. A machined bevel uses 6 faces,
    // 12 chamfer strips and 8 corner planes with rounded shading normals.
    void box(V p, V d, Mat m, float bevel = 0) {
        if (min({d.x, d.y, d.z}) < 1e-7f) return;
        V r = d * .5f;
        float e = min(bevel, min({r.x, r.y, r.z}) * .94f);
        if (e <= 0) {
            U base = vertices.size();
            for (int i = 0; i < 8; i++)
                vert(p + r * V{i & 1 ? 1.f : -1.f, i & 2 ? 1.f : -1.f, i & 4 ? 1.f : -1.f});
            for (int j = 0; j < 3; j++) {
                int b = 1 << j, c = 1 << ((j + 1) % 3), a = 1 << ((j + 2) % 3);
                quad(base, base + a, base + a + c, base + c, m);
                quad(base + b, base + b + c, base + b + a + c, base + b + a, m);
            }
            return;
        }
        for (int j = 0; j < 3; j++) {
            V ax{}, ay{}, az{};
            int h = (j + 1) % 3, k = (j + 2) % 3;
            ax[j] = 1;
            ay[h] = 1;
            az[k] = 1;
            for (float s : {-1.f, 1.f}) {
                rect(p + ax * (r[j] * s), ay * (r[h] - e), az * (r[k] - e), m);
                for (float f : {-1.f, 1.f}) {
                    V a = p + ax * (s * r[j]) + ay * (f * (r[h] - e));
                    V b = p + ax * (s * (r[j] - e)) + ay * (f * r[h]);
                    V n = norm(ax * s + ay * (f * .17f)), l = norm(ay * f + ax * (s * .17f));
                    V z = az * (r[k] - e);
                    U i = vert(a - z, n);
                    vert(a + z, n);
                    vert(b + z, l);
                    vert(b - z, l);
                    quad(i, i + 1, i + 2, i + 3, m);
                }
            }
        }
        for (int i = 0; i < 8; i++) {
            V q = {i & 1 ? 1.f : -1.f, i & 2 ? 1.f : -1.f, i & 4 ? 1.f : -1.f};
            V a = p + q * (r - V(e));
            tri(a + X * (e * q.x), a + Y * (e * q.y), a + Z * (e * q.z), m, norm(q));
        }
    }
    void link(V a, V b, float r, Mat m, int slices = 7) {
        V n = norm(b - a), l = tangent(n), u = cross(n, l);
        U start = vertices.size();
        for (int i = 0; i < slices; i++) {
            float phi = tau * i / slices;
            V f = l * cosf(phi) + u * sinf(phi);
            vert(a + f * r, f);
            vert(b + f * r, f);
        }
        for (int i = 0; i < slices; i++) {
            U a = start + 2 * i, b = start + 2 * ((i + 1) % slices);
            quad(a, b, b + 1, a + 1, m);
        }
    }
    // Revolve a profile around Y. All trigonometric samples are shared
    // across adjacent strips so the edges line up at subpixel scale.
    void band(V o, float r0, float y0, float r1, float y1, Mat m, int n = 128, float start = 0,
              float end = tau) {
        if (abs(y0 - y1) < 1e-7f && abs(r0 - r1) < 1e-7f) return;
        U base = vertices.size();
        for (int i = 0; i <= n; i++) {
            V d = xz(mix(start, end, float(i) / n));
            V normal = norm(d * (y1 - y0) + Y * (r0 - r1));
            vert(o + d * r0 + Y * y0, normal);
            vert(o + d * r1 + Y * y1, normal);
            if (i) {
                U a = base + 2 * (i - 1);
                quad(a, a + 1, a + 3, a + 2, m);
            }
        }
    }
    void cyl(V o, float r, float height, Mat side, int n = 48, float e = 0, const Mat* top = nullptr) {
        float a = height * .5f;
        e = min(e, min(r, a) * .96f);
        band(o, 0, -a, r - e, -a, side, n);
        if (e > 0) band(o, r - e, -a, r, -a + e, side, n);
        band(o, r, -a + e, r, a - e, side, n);
        if (e > 0) band(o, r, a - e, r - e, a, side, n);
        band(o, r - e, a, 0, a, top ? *top : side, n);
    }
    void sphere(V p, V radii, Mat m, int n = 12, int l = 8) {
        U start = vertices.size();
        for (int j = 0; j <= l; j++) {
            float ac = pi * (j / float(l) - .5f);
            for (int i = 0; i <= n; i++) {
                V dir = xz(tau * i / n, cosf(ac)) + Y * sinf(ac);
                V nor = norm({dir.x / radii.x, dir.y / radii.y, dir.z / radii.z});
                vert(p + dir * radii, nor);
                if (i && j) {
                    U k = start + j * (n + 1) + i;
                    quad(k, k - 1, k - n - 2, k - n - 1, m);
                }
            }
        }
    }
    void commit() {
        assert(state.empty());
        if (faces.empty()) return;
        scene = rtcNewScene(device);
        rtcSetSceneBuildQuality(scene, t < 52 ? RTC_BUILD_QUALITY_LOW : RTC_BUILD_QUALITY_MEDIUM);
        RTCGeometry geom = rtcNewGeometry(device, RTC_GEOMETRY_TYPE_TRIANGLE);
        rtcSetSharedGeometryBuffer(geom, RTC_BUFFER_TYPE_VERTEX, 0, RTC_FORMAT_FLOAT3, vertices.data(), 0,
                                   sizeof(Vertex), vertices.size());
        rtcSetSharedGeometryBuffer(geom, RTC_BUFFER_TYPE_INDEX, 0, RTC_FORMAT_UINT3, faces.data(), 0,
                                   sizeof(Face), faces.size());
        rtcCommitGeometry(geom);
        rtcAttachGeometry(scene, geom);
        rtcReleaseGeometry(geom);
        rtcCommitScene(scene);
    }
    void setup();
    void room();
    void orbit();
    void energy();
    void thermal();
    void assembly();
    void network();
    void forest();
    V sky(V d) const;
    V environment(V p, V d, float rough) const;
    V trace(V o, V d, float& depth, int bounce = 0) const;

    void material(Mat& m, V p, V uv, V n, V d, V& emission, V& normal) const;
};
struct Contact {
    float distance;
    U index;
    float u, v;
    V normal;
};
inline bool contact(RTCScene scene, V o, V d, Contact& c, float near = .00003f, float far = inf) {
    RTCRayHit ray;
    ray.ray = {o.x, o.y, o.z, near, d.x, d.y, d.z, 0, far, ~0u, 0, 0};
    ray.hit.geomID = RTC_INVALID_GEOMETRY_ID;
    rtcIntersect1(scene, &ray);
    if (ray.hit.geomID == RTC_INVALID_GEOMETRY_ID) return false;
    c = {ray.ray.tfar, ray.hit.primID, ray.hit.u, ray.hit.v, {ray.hit.Ng_x, ray.hit.Ng_y, ray.hit.Ng_z}};
    return true;
}
inline bool blocked(RTCScene scene, V o, V d, float far = inf) {
    RTCRay ray = {o.x, o.y, o.z, .00009f, d.x, d.y, d.z, 0, far, ~0u, 0, 0};
    rtcOccluded1(scene, &ray);
    return ray.tfar < 0;
}
