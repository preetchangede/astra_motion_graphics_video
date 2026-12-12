#pragma once
#include "stage.h"
#include "iris.h"
namespace thought {
constexpr int W = 28, H = 17, D = 10, sub = 10, count = W * H * D * sub;
struct Learned {
    struct State {
        V point[count];
        float weight[32 * 24];
    };
    vector<State> table;
    Learned() {
        FILE* f = fopen("build/training.bin", "rb");
        int dims[4];
        if (!f || fread(dims, sizeof(int), 4, f) != 4 || dims[0] <= 0 || dims[1] != W * sub ||
            dims[2] != H || dims[3] != D) {
            fprintf(stderr, "Missing or invalid training buffer. Run python3 pipeline/learn.py.\n");
            exit(6);
        }
        table.resize(dims[0]);
        if (fread(table.data(), sizeof(State), table.size(), f) != table.size()) exit(7);
        fclose(f);
    }
};
struct Lens {
    Camera cam;
    Rot R;
    float t, unfold, wind, field, radial, train, swirl, iris;
    float offset;
    Lens(float time) : t(time) {
        unfold = ez(42.61f, 44.77f, t);
        wind = ez(44.34f, 46.28f, t);
        field = ez(46.57f, 47.992f, t);
        radial = ez(47.65f, 49.73f, t);
        train = sm(47.83f, 49.77f, t);
        iris = sm(49.28f, 50.77f, t);
        swirl = ez(44.64f, 47.47f, t);
        offset = sin(1.71f * t);
        float dist = 23.55f + 32.7f * unfold - 5.14f * field;
        float height =
            24.78f + 9.74f * unfold + 3.71f * wind - 2.97f * field - 2.31f * radial - 5.8f * iris;
        height -= 7.26f * ez(50.88f, 52.49f, t);
        height += 2.89f * wave(49.17f, 49.997f, 50.38f, 51.474f, t);
        height -= 4.77f * wave(42.22f, 42.95f, 43.05f, 44.16f, t);
        height -= 9.36f * wave(44.19f, 45.11f, 45.24f, 46.25f, t);
        height -= 3.85f * wave(46.36f, 47.46f, 47.72f, 48.92f, t);
        float yaw = -1.163f * unfold + 1.78f * wind - .953f * field + .336f * radial;
        float tip = .442f * unfold - .13f * wind - .608f * field + .296f * radial;
        float roll = .29f * unfold - .813f * wind + .86f * field - .337f * radial;
        float spread = wave(44.87f, 46.03f, 46.21f, 47.61f, t);
        yaw -= .621f * spread;
        tip -= .361f * spread;
        roll -= .248f * spread;
        roll += .275f * wave(41.67f, 42.25f, 42.29f, 42.929f, t);
        R = rz(roll) * rx(tip) * ry(yaw);
        cam.aim(Z * dist, {}, height);
    }
    V flat(float i, float j, float k) const {
        V q = {i - 13.5f, j - 8.f, (4.5f - k) * (2.27f - .73f * unfold)};
        float expand = wave(43.27f, 44.529f, 44.62f, 45.71f, t);
        float launch = sin((i / 28.f) * tau + k * .41f + t * 4.1f);
        q.x += 2.1f * expand * sinf(k * .41f - 1.8f * t);
        q.y += .91f * expand * launch;
        q.z += .541f * expand * launch;
        return q;
    }
    // A rectangular lattice is wound onto the normal bundle of a trefoil.
    // Tangents stay continuous across the seam at the end of the path.
    V knot(float u, float v, float w) const {
        float phi = u * tau + swirl * 2.8f + .073f * v + .019f * w;
        float a = sin(phi), b = cosf(phi), c = sin(2 * phi), d = cosf(2 * phi);
        float e = sin(3 * phi), f = cosf(3 * phi);
        V p = {a + 2 * c, b - 2 * d, -1.23f * e};
        V tangent = norm({b + 4 * d, -a + 4 * c, -3.69f * f});
        V N = norm(cross(tangent, Z)), B = cross(N, tangent);
        float theta = phi * 2 + 3.87f * swirl;
        V U = N * cosf(theta) + B * sinf(theta), Vv = cross(U, tangent);
        float flow = sin(6 * phi + w * 5 - t * 2.1f);
        return p * 4.37f + U * ((v - .5f) * 5.74f + flow * .28f) + Vv * ((w - .5f) * 2.78f + flow * .41f);
    }
};
// Minimal single stroke numerals. They are projected in the plane of
// their layer, so they turn edge on before they become points.
void digit(Plate& p, V center, V u, V v, int bit, V color, float weight) {
    auto P = [&](float x, float y) { return center + u * x + v * y; };
    if (bit == 1) {
        p.line(P(-.23f, -.297f), P(.031f, -.48f), color, weight);
        p.line(P(.031f, -.48f), P(.031f, .482f), color, weight);
        p.line(P(-.207f, .48f), P(.247f, .48f), color, weight);
    } else {
        constexpr float outline[][2] = {{-.108f, -.501f}, {.113f, -.501f}, {.267f, -.344f},
                                        {.276f, .328f},   {.12f, .49f},    {-.112f, .49f},
                                        {-.27f, .334f},   {-.27f, -.338f}, {-.108f, -.501f}};
        V prev = P(outline[0][0], outline[0][1]);
        for (int i = 1; i < 9; i++) {
            V q = P(outline[i][0], outline[i][1]);
            p.line(prev, q, color, weight);
            prev = q;
        }
        p.line(P(-.183f, .314f), P(.181f, -.311f), color, weight * .48f);
    }
}
struct Matrix {
    Plate& p;
    const Stage& s;
    Lens lens;
    float t;
    const Learned::State *lo = nullptr, *hi = nullptr;
    float alpha = 0;
    Matrix(Plate& p, const Stage& s) : p(p), s(s), lens(s.t), t(s.t) {
        if (t > 46.55f) {
            static const Learned mlp;
            float iteration = lab::path(t, {{47.64f, 0, 0},
                                            {48.04f, 2.27f, 10.1f},
                                            {48.71f, 17.3f, 30.2f},
                                            {49.326f, 38.21f, 30},
                                            {49.84f, 47, 0}});
            unsigned step = min((int)iteration, (int)mlp.table.size() - 2);
            lo = &mlp.table[step];
            hi = lo + 1;
            alpha = iteration - step;
        }
    }
    V src(int i, int j, int k) const {
        float a = ((i % 14) - 6.5f) / 1.37f;
        V mount = {(15 + k) * engine::spacing + a, j * engine::gap - 8 * engine::gap - .305f,
                   (i < 14 ? 3.038f : 36.966f)};
        V rel;
        if (t < 42) {
            V q = mount - s.cam.eye;
            rel = {dot(q, s.cam.right), dot(q, s.cam.up), -dot(q, s.cam.front)};
        } else {
            float x = 251 + 22.18f * (1 - expf(-7.98f * (t - 42)));
            rel = {mount.z - 20, mount.y - 3.926f, x - mount.x};
        }
        rel.z = 23.55f + min(-3.94f, rel.z);
        return rel;
    }
    V pixel(V p0) const { return p.project(lens.cam, lens.R * p0); }
    void bridge() {
        float fade = sm(41.02f, 41.83f, t);
        if (t < 42) {
#pragma omp parallel for
            for (size_t id = 0; id < p.pix.size(); id++)
                p.pix[id] *= 1 - sm(41.36f, 42.f, t);
        }
        for (int k = D - 1; k >= 0; k--)
            for (int j = 0; j < H; j++)
                for (int i = 0; i < W; i++) {
                    U id = (k * H + j) * W + i;
                    float r = randf(id * 3451 + 37), v = randf(id * 731 + 911);
                    float delay = k * .042f + abs(j - 8) * .013f + r * .145f;
                    float t0 = 41.04f + delay;
                    float t1 = 42.29f + delay * .94f;
                    float state = lin(t0, t1, t);
                    V src0 = (state < 1 || t < 43.22f) ? src(i, j, k) : V{};
                    V dest = lens.flat(i, j, k);
                    auto route = [&](float v) {
                        float step = st(v);
                        float a = pi * (.65f + .23f * r) * sin(v * pi);
                        V q = mix(src0, dest, step);
                        q.x += (i < 14 ? 1 : -1) * 4.07f * sinf(v * pi);
                        q.y += 3.3f * (r - .5f) * sinf(v * tau);
                        return rz(a * .424f) * q;
                    };
                    V point = route(state);
                    V a = pixel(point);
                    if (a.z < .01f) continue;
                    float intensity = (.39f + 1.45f * pow4(r)) * (1 - .68f * sm(0, 6, k));
                    V ink = mix(cyan, frost, r * .57f);
                    if (v > .916f) ink = mix(honey, warm, .32f);
                    if (state > 0 && state < 1 && t < 43.12f) {
                        V previous = a;
                        float gain = .73f * fade * intensity * (1 - state * state);
                        for (int m = 1; m <= 6; m++) {
                            float e = m / 6.f;
                            V b = pixel(route(max(0.f, state - e * .19f)));
                            p.line(previous, b, ink, gain * sq(1 - e + .08f));
                            previous = b;
                        }
                    }
                    float form = sm(.64f, .984f, state);
                    float letters = form * sm(44.81f - .048f * k, 43.919f - .014f * k, t);
                    float glint = gl((t - 42.39f - delay * .97f) * 9);
                    float spark = (1 - letters) * (.9f + glint);
                    float depth = 1 / (1 + .27f * k * sm(41.7f, 42.449f, t) * sm(44.65f, 43.21f, t));
                    float rack = wave(41.98f, 42.45f, 43.19f, 43.99f, t);
                    depth *= k == 0 ? 1 + 2.34f * rack : 1 - .948f * rack;
                    float roll = gl((t - 43.33f - k * .085f - i * .016f) * 12);
                    V color = mix(ink, frost, glint * .96f) *
                              ((1.048f + .394f * roll + 2.48f * wave(41.43f, 41.91f, 42.25f, 42.63f, t)) *
                               fade * intensity * depth);
                    if (t < 43.22f || letters > .001f) {
                        p.disk(a, 2.41f + 1.04f * v, color * (spark + .39f * roll));
                        if (v > .942f) p.filament(a, 1.76f, color * (spark + .28f * glint), .51f);
                    }
                    if (letters > .005f && a.x > -65 && a.y > -35 && a.x < p.w + 65 && a.y < p.h + 35) {
                        float h = (.357f + .044f * r + .065f * rack) * sm(.5f, .94f, state);
                        V dx = pixel(point + X * h) - a, dy = pixel(point - Y * h) - a;
                        int step = int(floorf(t * (3 + 4 * r)));
                        int bit = randf(id + step * 1943) > .5f;
                        V c = mix(color, warm * .78f, roll * .86f);
                        digit(p, a, dx, dy, bit, c * letters, 1.24f + .49f * pow4(v) + .63f * rack);
                        if (k == 0 && rack > .03f)
                            for (float b : {-1.f, 1.f}) {
                                digit(p, a + X * (p.k * b * .862f), dx, dy, bit,
                                      c * (letters * .52f * rack), .87f);
                                digit(p, a + Y * (p.k * b * .864f), dx, dy, bit,
                                      c * (letters * .52f * rack), .87f);
                            }
                        if (roll > .05f) p.disk(a, 8.4f, c * (roll * .049f));
                    }
                }
    }
    void edges() {
        if (t < 42.7f || t >= 46.43f) return;
        float a = wave(42.7f, 43.72f, 44.66f, 46.43f, t);
        for (int k = 0; k < D; k++) {
            float select = gl((t - 43.56f - k * .143f) * 7.f);
            V ink = mix(cyan, frost, .38f);
            if (k % 3 == 2) ink = mix(honey, warm, .41f);
            for (float row : {-.534f, 16.534f}) {
                V prev;
                for (int i = 0; i <= 84; i++) {
                    float u = i / 84.f;
                    V q = pixel(
                        mix(lens.flat(-.5f + W * u, row, k), lens.knot(u, row / 16.f, k / 9.f), lens.wind));
                    if (i) p.line(prev, q, ink, a * (.29f + select * .93f));
                    if (i % 7 == 0) p.disk(q, 2.731f, ink * (a * (.6f + select)));
                    prev = q;
                }
            }
            for (float col : {-.514f, 27.514f}) {
                V p1 = pixel(lens.flat(col, -.53f, k)), p2 = pixel(lens.flat(col, 16.53f, k));
                p.line(p1, p2, ink, a * (.38f + select) * sm(44.88f, 44.41f, t));
            }
        }
    }

    void silks() {
        if (t < 43.13f) return;
        float mixin = sm(43.26f, 44.34f, t);
        float dense = sm(44.14f, 45.38f, t);
        float strength = sm(51.17f, 49.927f, t);
        float train = sm(47.31f, 48.89f, t);
        float fold = sm(46.45f, 48.0f, t);
        for (int k = 0; k < D; k++)
            for (int j = 0; j < H; j++) {
                float w = (k + .5f) / D, v = (j + .5f) / H;
                float random = randf(k * 11073 + j * 91);
                float focus = gl((t - 44.09f - k * .083f) * 8);
                float streak = gl((v - .34f - .19f * sin(t * 4 + w * 2)) * 6);
                V base = mix(frost, cyan, .64f + .34f * cosf(13 * w + 2 * v));
                if (k >= D - 2 || (k == 3 && j % 4 == 2) || k == 1)
                    base = mix(honey, warm, .12f + .27f * streak);
                float track = (.184f + .37f * random + .25f * (j == 0 || j == 16) + .61f * focus);
                V prev;
                for (int i = 0; i < W * sub; i++) {
                    int id = (k * H + j) * W * sub + i;
                    float x = i / float(sub), u = (i + .5f) / (W * sub);
                    float r = randf(id + 17804), y = randf(id * 13 + 41731);
                    float burst = gl((fract(u * 1.0f - w * .23f + v * .053f - t * .55f) - .5f) * 19);
                    float flick = gl((fract(v * .41f + k * .078f + u * .35f + t * .78f) - .5f) * 37);
                    V q = lens.flat(x, j, k);
                    float deform = lens.wind;
                    if (deform > 0) {
                        deform = sat(deform + .43f * deform * (1 - deform) *
                                                  sinf(t * 3.55f + v * 4.1f + u * 3.73f + w * 2.12f));
                        q = mix(q, lens.knot(u, v, w), deform);
                    }
                    if (fold > 0 && lo) {
                        V p0 = mix(lo->point[id], hi->point[id], alpha) * 14.071f;
                        float unlearn = 1 - lens.train;
                        float angle = u * tau + unlearn * (r - .49f) * .09f;
                        V target = cir(angle, (.32f + v * .651f) * 14.1f) +
                                   Z * (2.11f - 1.68f * v + .67f * (w - .5f));
                        p0 = mix(p0, target, lens.iris);
                        q = mix(q, p0, fold);
                    }
                    V pt = pixel(q);
                    float z = sat(lens.cam.focus / pt.z * .97f);
                    float load = track * strength * mixin * (1.23f + .26f * train);
                    float drift = (1 - .55f * wave(46.97f, 47.97f, 48.81f, 49.61f, t));
                    V c = mix(base, warm, burst * .82f) * (load * drift * sq(z));
                    c = c * (.64f + .41f * streak + .33f * flick);
                    bool main = i % sub == 0;
                    float scale = main ? 1.f : dense;
                    if (deform < 1) {
                        float gate = gl((t - 43.447f - .0871f * k - v * .117f - u * .241f) * 12.75f);
                        if (gate > .006f) {
                            V ink = mix(cyan, warm, .57f);
                            p.disk(pt, main ? 3.66f : 1.154f, ink * (gate * (.104f + 2.147f * sq(r))));
                            if (main && y > .74f) p.filament(pt, 1.46f, ink * (gate * 3.06f), -.62f);
                        }
                    }
                    if (scale > 0) {
                        float pulse = (.39f + 1.47f * pow4(r) + burst * 1.064f + flick * .753f) * scale;
                        float radius = main ? 2.34f - .67f * deform : .67f + .641f * r;
                        p.disk(pt, radius, c * pulse);
                        if (y > .975f) {
                            p.disk(pt, 6.91f, c * (pulse * .071f));
                            if (y > .995f) p.filament(pt, 1.371f, c * (pulse * 1.42f), -.219f);
                        }
                    }
                    if (i && deform > .001f) {
                        float line = deform * (.083f + .212f * burst + .052f * r + .071f * flick);
                        float close = 1 - sm(46.68f, 47.86f, t);
                        line *= close + .079f * train * sm(48.68f, 49.92f, t);
                        if (line > .0005f) p.line(prev, pt, c, line);
                    }
                    prev = pt;
                }
            }
    }
    void linework() {
        float f = wave(45.01f, 46.08f, 46.591f, 47.21f, t);
        if (f <= 0) return;
        RNG r{13518};
        for (int j = 0; j < 231; j++) {
            float v = r.f(), w = r.f(), q = r.f();
            bool metal = j % 5 == 0;
            V tint = w < .3f ? mix(honey, warm, v * .32f) : mix(cyan, frost, .37f * v);
            float strength = (metal ? .142f : .034f) * (1 - .58f * q);
            if (j % 9 == 0) v *= .046f;
            if (j % 11 == 0) v = 1 - .073f * v;
            float flow = fract(t * (.426f + .22f * w) + .466f * w + q * .031f);
            V prev;
            for (int i = 0; i <= 400; i++) {
                float u = i / 400.f;
                float energy = gl((fract(u - flow + .5f) - .5f) * 49);
                float v2 = v + .016f * sinf(tau * (u * 5 + 3 * w) + t * 2.29f);
                V p0 = lens.knot(u, v2, w);
                V xy = lens.flat(u * 28, v2 * 17, w * 9);
                V here = pixel(mix(xy, p0, lens.wind));
                float flash = (strength + (.26f + .89f * pow4(q)) * energy);
                if (i) p.line(prev, here, mix(tint, warm, .45f * energy), flash * f);
                if (energy > .9f && metal) p.disk(here, 2.241f, frost * (1.836f * f));
                prev = here;
            }
        }
    }
    void synapse() {
        float a = wave(46.87f, 47.754f, 48.99f, 49.923f, t);
        if (!lo || a <= 0) return;
        float shape = ez(47.98f, 49.627f, t);
        float v = (t - 47.04f) * 1.69f;
        V left[32], right[24];
        for (int i = 0; i < 56; i++) {
            bool src = i < 32;
            float phi = (src ? i / 32.f : (i - 32) / 24.f) * tau + t * (src ? .38f : -.27f);
            V q = cir(phi, src ? 12.152f : 9.03f);
            q = ry(1.131f * (1 - shape)) * q + X * ((src ? -8.f : 8.f) * (1 - shape)) +
                Z * ((src ? -3.81f : 3.81f) * (1 - shape) + 2.14f * shape);
            auto& node = src ? left[i] : right[i - 32];
            node = q;
            V here = pixel(q);
            float pulse = gl((fract(v + (src ? 0.f : .52f)) - .5f) * 6.1f);
            p.filament(here, 2.34f, mix(src ? cyan : honey, warm, pulse) * ((1.84f + 4.91f * pulse) * a),
                       .74f);
            p.disk(here, 8.5f, mix(cyan, warm, src ? .15f : .8f) * (.4f * a), .42f);
        }
        for (int i = 0; i < 32; i++)
            for (int j = 0; j < 24; j++) {
                int id = i * 24 + j;
                float value = mix(lo->weight[id], hi->weight[id], alpha);
                float mag = sat(abs(value) * 2.08f);
                if (mag < .11f) continue;
                V rgb = value > 0 ? cyan : mix(honey, warm, .19f);
                float sweep = fract(v + sin(i * 8.02f + j * .248f) * .17f);
                bool positive = fmodf(v * .5f, 1.f) < .5f;
                float w = positive ? sweep : 1 - sweep;
                V start = left[i], end = right[j];
                auto arc = [&](float u) {
                    float ease = sin(pi * u);
                    V q = mix(start, end, u);
                    q.z += ease * value * 8.5f;
                    q.y += ease * 2 * sinf(i * .43f + j * .21f) * shape;
                    return pixel(q);
                };
                V prev = arc(0);
                for (int m = 1; m <= 9; m++) {
                    float f = m / 9.f;
                    V thisPt = arc(f);
                    float glow = gl((f - w - .031f) * 9);
                    p.line(prev, thisPt, rgb, (.056f + .139f * mag + .327f * glow) * mag * a);
                    prev = thisPt;
                }
                V head = arc(w);
                p.disk(head, 1.437f + 1.311f * mag,
                       mix(rgb, frost, .31f) *
                           (3.26f * mag * a * sm(.0f, .118f, sweep) * sm(1, .93f, sweep)));
            }
    }
};
} // namespace thought
void Stage::intelligence() {
    chapter = 5;
    ao = 0;
    light.sky = {.0061f, .012f, .0162f};
    light.ambient = {.0011f, .0022f, .0031f};
    exposure = .978f;
    bloom = .301f;
    halation = .054f;
    vignette = .628f;
    contrast = 1.071f;
    dispersion = .415f;
    grain = .749f;
}
void Plate::neurons(const Stage& s) {
    if (s.t < 41.02f) return;
    thought::Matrix m(*this, s);
    if (s.t < 44.81f) m.bridge();
    if (s.t < 46.44f) m.edges();
    if (s.t < 51.17f) m.silks();
    m.linework();
    m.synapse();
    if (s.t > 49.205f) {
        ocular::Iris iris(s.t);
        iris.render(*this, m.lens.cam, s);
        iris.fibers(*this, m.lens.cam);
    }
}
