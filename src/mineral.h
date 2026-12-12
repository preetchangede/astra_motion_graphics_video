#pragma once
#include "stage.h"
namespace mineral {
constexpr float fracture = 172 / 30.f;
struct Plane {
    V n;
    float w;
};
struct Poly {
    V n;
    vector<V> v;
};
using Solid = vector<Poly>;
// Clip one convex crystal by a family of half spaces. Cut faces are
// sorted in a frame local to their plane, including the new closing cap.
void clip(Solid& shape, Plane e) {
    vector<V> ring;
    for (Poly& f : shape) {
        if (f.v.empty()) continue;
        vector<V> out;
        V a = f.v.back();
        float da = dot(a, e.n) - e.w;
        for (V b : f.v) {
            float db = dot(b, e.n) - e.w;
            if ((da < 0) != (db < 0)) {
                V p = mix(a, b, da / (da - db));
                ring.push_back(p);
                out.push_back(p);
            }
            if (db < 0) out.push_back(b);
            a = b;
            da = db;
        }
        f.v.swap(out);
    }
    if (ring.size() >= 3) {
        V mid = accumulate(ring.begin(), ring.end(), V{}) / float(ring.size());
        V u = tangent(e.n), v = cross(e.n, u);
        auto angle = [&](V x) { return atan2f(dot(x - mid, v), dot(x - mid, u)); };
        sort(ring.begin(), ring.end(), [&](V a, V b) { return angle(a) < angle(b); });
        vector<V> clean;
        for (V p : ring)
            if (clean.empty() || (clean.back() - p).len2() > 1e-9f) clean.push_back(p);
        if (clean.size() > 2) shape.push_back({e.n, clean});
    }
    shape.erase(remove_if(shape.begin(), shape.end(), [](const Poly& f) { return f.v.size() < 3; }),
                shape.end());
}
struct Object {
    V center;
    vector<Vertex> verts;
};
struct Sand {
    Solid hull;
    vector<Plane> planes;
    vector<Object> fragment;
    Object whole;
    V silhouette(V p) const {
        V x = mix(p, norm(p) * .89f, .19f);
        x += norm(x) * (.035f * fb(p * 6, 4) + .004f * noise(p * 90));
        return x * V{1.045f, .895f, .77f} + V{p.y * .097f, p.z * .076f, 0};
    }
    Sand() {
        RNG rng{71341};
        for (V n : {X, Y, Z, -X, -Y, -Z}) {
            V u = tangent(n) * 2, v = cross(n, u);
            hull.push_back({n, {n * 2 - u - v, n * 2 + u - v, n * 2 + u + v, n * 2 - u + v}});
        }
        for (int j = 0; j < 49; j++) {
            float v = (j + .5f) / 49 * 2 - 1;
            V n = norm(cir(2.399963f * j, root(1 - v * v)) + Z * v + rng.vec() * .12f);
            float d = .91f + .13f * rng.z();
            planes.push_back({n, d});
            clip(hull, planes.back());
        }
        for (auto& f : hull) {
            V mid = accumulate(f.v.begin(), f.v.end(), V{}) / float(f.v.size());
            V a = f.v.back();
            for (V b : f.v) {
                facet(whole, mid, a, b, f.n, 4, true);
                a = b;
            }
        }
        vector<V> seeds;
        while (seeds.size() < 103) {
            V p = rng.vec();
            bool inside = true;
            for (auto& e : planes)
                if (dot(e.n, p) > e.w) {
                    inside = false;
                    break;
                }
            if (inside) seeds.push_back(p);
        }
        for (V p : seeds) {
            Solid cell = hull;
            for (V q : seeds) {
                if ((p - q).len2() < 1e-12f) continue;
                V d = norm(q - p);
                clip(cell, {d, dot(d, (p + q) * .5f)});
            }
            Object m;
            m.center = silhouette(p);
            for (auto& face : cell)
                for (size_t i = 2; i < face.v.size(); i++)
                    facet(m, face.v[0], face.v[i - 1], face.v[i], face.n, 1, false);
            fragment.push_back(move(m));
        }
    }
    void facet(Object& obj, V a, V b, V c, V n, int levels, bool smooth) {
        if (levels) {
            V x = (a + b) * .5f, y = (b + c) * .5f, z = (c + a) * .5f;
            facet(obj, a, x, z, n, levels - 1, smooth);
            facet(obj, x, b, y, n, levels - 1, smooth);
            facet(obj, z, y, c, n, levels - 1, smooth);
            facet(obj, x, y, z, n, levels - 1, smooth);
            return;
        }
        V flat = norm(cross(silhouette(b) - silhouette(a), silhouette(c) - silhouette(a)));
        if (dot(flat, n) < 0) flat = -flat;
        for (V p : {a, b, c}) {
            V N = flat;
            if (smooth) {
                V S{};
                for (auto& e : planes)
                    S += e.n * gl((dot(e.n, p) - e.w) * 28);
                S = norm(S + norm(p) * .19f);
                S = norm(V{S.x, S.y * 1.18f - S.x * .096f, S.z * 1.28f - S.y * .1f});
                N = norm(mix(S, flat, .29f));
            }
            obj.verts.push_back({silhouette(p), N, p});
        }
    }
};
inline float shatter(float t) {
    float d = max(0.f, t - fracture);
    return 1.64f * (1 - expf(-7.9f * d)) + .629f * d;
}
inline V orbit(V seed, float u, float v, float time) {
    float gate = sm(7.26f + .49f * u, 9.32f + .39f * v, time);
    float a = atan2f(seed.z, seed.x) + .35f * seed.y + time * 1.83f - 14.36f;
    float radius = (.34f + 2.68f * u) * sm(9.88f, 8.08f, time);
    V at = xz(a, radius) + Y * (.016f + (.29f + v * .64f) * sm(9.58f, 8.07f, time));
    return mix(seed, at, gate);
}
} // namespace mineral
void Stage::sand() {
    using namespace mineral;
    static const Sand crystal;
    chapter = 1;
    float pull = ez(1.02f, 4.52f, t), pre = sm(4.54f, 5.72f, t), burst = shatter(t);
    float trail = sm(5.733f, 7.78f, t), drop = ez(6.67f, 9.85f, t);
    float d = 4.64f + burst * .24f;
    V center = {-.22f * (1 - pull) + .037f * trail, .14f * (1 - pull), 0};
    float tilt = .132f + .13f * sin(t * .58f) + drop * .81f;
    V eye = center + V{0, d * sinf(tilt), d * cosf(tilt)};
    float height = .78f + pull * 1.78f - pre * .12f + burst * .22f + drop * 1.8f;
    cam.aim(eye, center, height, -.24f * (1 - pull) + .096f * trail - .219f * drop);
    cam.aperture = mix(82.f, 28.f, pull) + 27 * trail;
    cam.focus = d - .635f - .09f * pull + .91f * trail;
    light.ambient = {.0023f, .0035f, .0053f};
    light.sky = {.043f, .056f, .067f};
    light.rotate = -.49f + t * .183f + drop * .27f;
    light.travel = -1.84f + 2.3f * pull + .51f * trail;
    light.key = warm * 1.18f;
    light.fill = frost * .77f;
    light.rim = mix(honey, warm, .07f) * 1.82f;
    light.low = ember * .27f;
    light.blade = -1.13f + .96f * sm(.42f, 2.7f, t) + 1.08f * sm(3.28f, 5.65f, t);
    light.intensity = 1;
    exposure = .89f;
    contrast = 1.079f;
    grain = .72f;
    bloom = .207f;
    halation = .13f;
    ao = .65f;
    param[0] = .47f + burst * .22f;
    param[1] = sm(4.49f, 5.77f, t);
    param[2] = sm(7.29f, 9.04f, t);
    param[3] = burst;
    param[4] = sm(.42f, 2.11f, t);
    param[5] = sm(0.45f, 2.44f, t);
    black = 1 - sm(.36f, 1.62f, t);
    Rot spin = rz(-.36f + .137f * t) * ry(-.5f + .357f * t) * rx(.27f + .123f * t);
    auto render = [&](const Object& m, V p, Rot r, float size, float id) {
        if (size < .0001f) return;
        U first = vertices.size();
        for (auto& v : m.verts)
            vertices.push_back({p + r * (v.p - m.center) * size, r * v.n, v.uv});
        for (U i = first; i < vertices.size(); i += 3)
            triangle(i, i + 1, i + 2, {Quartz, {1, .81f, .51f}, .082f, id});
    };
    if (t < fracture)
        render(crystal.whole, {}, spin, 1, 0);
    else {
        RNG rn{1321};
        for (auto& m : crystal.fragment) {
            float u = rn.f(), v = rn.f();
            V q = spin * m.center;
            V offset = norm(q + rn.vec() * .285f) * burst * (.24f + .85f * rn.f());
            q += offset;
            q = ry(.29f * burst) * q;
            float amp = sm(9.36f + .32f * u, 7.96, t);
            render(m, orbit(q, u, v, t), axis(rn.dir(), rn.z() * burst * 1.81f) * spin, amp, 1 + u);
        }
        // Nearby grit has thickness and parallax, with accelerated spin after rupture.
        for (int i = 0; i < 2860; i++) {
            float u = rn.f(), v = rn.f();
            V dir = rn.dir();
            V p = ry(.306f * burst) * (dir * (.11f + .54f * u + (.21f + 1.49f * v) * burst));
            float size = (.006f + .037f * pow4(rn.f())) * sm(9.6f, 8.41f, t);
            V q = orbit(p, u, v, t);
            push(q, axis(rn.dir(), burst * rn.z() * 3), size);
            V a = -X * .97f, b = Y * .84f, c = Z * .64f, k = V{.9f, -.5f, -.4f};
            Mat piece{Metal, mix(chrome.albedo, honey, u), .14f};
            if (i % 8 == 0 || t > 7.8f + .88f * v)
                piece = glow(mix(warm, honey, v) * (.66f + 3 * sq(u) + 5 * param[2]));
            tri(a, b, c, piece);
            tri(b, c, k, piece);
            tri(k, a, c, piece);
            tri(k, a, b, piece);
            pop();
        }
    }
}
inline V mineralNoise(V p) {
    return {noise(p * 7), noise(p * 8.1f + X * 9), noise(p * 9 + Z * 7)};
}
V Stage::inQuartz(V p, V d, V n, V uv, Mat m) const {
    using namespace mineral;
    // Banded fluid inclusions, scratches and pits on weathered quartz.
    float grain = noise(uv * 176), facet = noise(uv * 39);
    float f = fb(uv * 4, 4);
    V rough = V{grain, noise(uv * 199 + X * 8), noise(uv * 264 + Z * 13)};
    float pit = sm(.33f, .82f, facet + grain * .38f);
    V normal = norm(n + mineralNoise(uv) * .094f + rough * (.027f + pit * .166f));
    float a = sat(-dot(normal, d));
    V incoming = environment(p, reflect(d, normal), .095f);
    V c = incoming * (.083f + .71f * pow5(1 - a));
    // Snell at the air/mineral interface. Follow critical-angle reflections
    // inside the hull to find which studio source we see through the grain.
    const float ior = 1.485f, eta = 1 / ior;
    V ray = d * eta + normal * (eta * a - root(1 - eta * eta * (1 - a * a)));
    V path = p + ray * .00034f;
    float travel = 0;
    V pass;
    for (int j = 0; j < 5; j++) {
        Contact h;
        if (!contact(scene, path, ray, h, .00021f, 3.2f)) {
            pass = environment(path, ray, .17f);
            break;
        }
        V q = path + ray * h.distance;
        travel += h.distance;
        auto i = faces[h.index];
        auto &f1 = vertices[i.a], &f2 = vertices[i.b], &f3 = vertices[i.c];
        V out = f1.n * (1 - h.u - h.v) + f2.n * h.u + f3.n * h.v;
        out = norm(out.len2() < .01f ? h.normal : out);
        if (dot(out, ray) < 0) out = -out;
        float cs = sat(dot(ray, out));
        float k = 1 - sq(ior) * (1 - cs * cs);
        if (k > 0) {
            V exit = ray * ior + out * (sqrtf(k) - ior * cs);
            pass = environment(q, exit, .11f) +
                   warm * (gl((exit.y + .34f) / .152f) * sm(-.12f, -.71f, exit.z) * 1.74f);
            break;
        }
        ray = reflect(ray, out);
        path = q + ray * .00024f;
    }
    float oc = sm(-.6f, .48f, f + .15f * facet);
    V trans = expv(V{-.35f, -.72f, -1.45f} * (travel * (.55f + oc)));
    c += pass * trans * (.92f - .6f * pow5(1 - a)) * (1 - .29f * sm(3.2f, 4.91f, t));
    float bands = uv.y * 28 + uv.x * 12 + f * 3;
    float scratch = sm(.84f, .996f, ::tri(bands + facet * .12f)) * (.14f + .86f * pit);
    float veil = gl((f - .127f) * 46) * (.13f + .41f * sat(facet + .24f));
    c +=
        mix(warm, honey, .72f) * ((.027f + .058f * oc + .033f * grain) * (.33f + 1.64f * sat(-n.x + .25f)) +
                                  pit * .077f + scratch * .13f + veil);
    // The seam propagates from the lower corner across the local coordinates.
    float crack = uv.z - .49f * uv.y + .21f * uv.x + .065f + .135f * fb(uv * 5) + .018f * facet;
    float branch = uv.z + .58f * uv.y + .21f * uv.x + .132f + f * .119f;
    float reach = sm(uv.y - .24f, uv.y + .05f, 2.31f * param[1] - 1.07f);
    float hair = gl(crack * 273) + .35f * g(crack * 60) + .021f * g(crack * 12) +
                 sm(.72f, .096f, abs(uv.y)) * .76f * g(branch * 284);
    hair +=
        g((crack + uv.y * .63f - .183f + facet * .014f) * 415) * wave(.26f, .32f, .38f, .64f, uv.y) * .52f;
    hair +=
        g((branch - uv.y * .51f - .116f + f * .035f) * 410) * wave(-.48f, -.31f, -.24f, -.19f, uv.y) * .47f;
    hair +=
        g((crack - uv.y * 1.35f - .55f + f * .022f) * 377) * wave(-.53f, -.44f, -.26f, -.13f, uv.y) * .3f;
    c *= 1 - .42f * reach * gl((crack + .017f) * 57);
    c += mix(ember, honey, .38f) * ((.011f + reach * param[1] * 24) * hair);
    if (t >= fracture)
        c += honey * (3.1f * hit(t, fracture, .13f) + param[2] * 1.32f) * (.11f + m.a * .37f);
    c = c * mix(.12f, 1.f, param[4]) *
        (.14f + .86f * sm(-.98f, .34f, .73f * param[5] - .29f - uv.x * .72f));
    return c;
}
void Plate::sparks(const Stage& s) {
    using namespace mineral;
    RNG rng{2357};
    float t = s.t, burst = s.param[3];
    for (int i = 0; i < 3300; i++) {
        V p = rng.vec() * V{3, 2, 2.5} + Y * (.039f * t);
        V q = project(s.cam, p);
        float r = rng.f();
        V color = mix(honey, warm, rng.f()) * (.23f * pow4(r) * (.54f + .46f * cosf(i + 1.9f * t)));
        if (q.x < 0 || q.y < 0 || q.x >= w || q.y >= h || q.z > z.at(q.x, q.y) || p.len2() < 1.19f)
            continue;
        float coc = 1 + 3 * abs(q.z - s.cam.focus);
        disk(q, .79f * coc, color * (sm(9.62f, 8.65f, t) / coc));
    }
    if (t < fracture) return;
    float onset = sm(fracture, fracture + .061f, t), end = sm(9.63f, 8.1f, t);
    for (int i = 0; i < 24700; i++) {
        V d = rng.dir();
        float u = rng.f(), v = rng.f(), k = rng.f();
        float speed = (.18f + 2.17f * k);
        V seed = d * (.48f * u + speed * burst);
        float spin = .25f * burst;
        V p = orbit(ry(spin) * seed, u, v, t);
        V q = project(s.cam, p);
        if (q.x < 1 || q.x >= w - 1 || q.y < 1 || q.y >= h - 1 || q.z < .4f || q.z > z.at(q.x, q.y))
            continue;
        float a = pow4(v);
        float bokeh = min(10.f, abs(q.z - s.cam.focus) * 2);
        V c = mix(honey, warm, k) * ((.099f + a * 2.6f) * onset * end);
        disk(q, .44f + .77f * a + .81f * bokeh, c / (1 + .83f * bokeh * bokeh));
        if (i % 129 == 0) filament(q, 1.52f, c, .48f);
        if (burst < 2.1f) line(q, project(s.cam, p - d * (.19f * speed * hit(t, fracture, .18f))), c, .49f);
    }
}
