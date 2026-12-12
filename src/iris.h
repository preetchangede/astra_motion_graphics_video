#pragma once
#include "stage.h"
namespace ocular {
// The muscle field is parameterized in polar space. Periodic noise
// removes the seam where the two ends of the parameter meet.
struct Stroma : Grid<V> {
    static float periodic(float a, float r, float count) {
        return mix(noise(a * count, r), noise((a - 1) * count, r), sm(0, 1, a));
    }
    Stroma() : Grid<V>(4096, 832) {
#pragma omp parallel for schedule(dynamic, 3)
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++) {
                float u = i / (w - 1.f), theta = u * tau, v = j / (h - 1.f);
                float band = periodic(u, 1.73f * v, 19);
                float crimp = periodic(u, 2.87f * v, 65);
                float twist =
                    (band * .0036f + .00125f * crimp + .0011f * sinf(theta * 7 + 5 * v)) * sinf(pi * v);
                float ridge = .223f + .091f * periodic(u, 7, 27) + .041f * periodic(u, 3, 61) +
                              .019f * periodic(u, 0, 131);
                float crest = v - ridge;
                float fibers = (u + twist) * 512;
                float dune = noise(fibers, v * 3.175f);
                float hair = noise(fibers * 2, v * 6.71f);
                float micro = noise(fibers * 4, v * 12.667f);
                float net = periodic(u, v * 8.98f, 149);
                float cavity = sm(.118f, .72f, net + .469f * crimp) * g(crest * 7.4f);
                float radial = sm(0, .067f, v) * sm(1.01f, .715f, v);
                float detail =
                    .17f * band + .23f * crimp + .23f * dune + .174f * hair + .081f * micro + .096f * net;
                float ridges = .41f + .37f * sm(-.38f, .38f, dune + .61f * hair) + detail;
                float light = radial * sq(max(.089f, ridges)) * (1 - .96f * cavity);
                float dark = g((v - .83f - .031f * crimp) * 79);
                float ring = gl((crest + .015f * hair) * 63) + .48f * g((crest - .044f) * 64);
                float core = .074f * g(crest * 14) + ring * (.261f + .187f * dune);
                float shine = gl((dune + .26f * hair + .31f * net) * 13);
                float fire = radial * (.086f * shine + .032f * g(hair * 8) + core);
                float gold = sm(.51f, .098f, v + detail * .26f + .19f * band);
                at(i, j) = {light * (1 - .51f * dark) + fire, gold, fire + .006f * shine + .034f * dark};
            }
    }
    V field(float ang, float u) const { return get(fract(ang / tau) * (w - 1), sat(u) * (h - 1)); }
};
struct Iris {
    float t, opening, flare, aperture, pupil, curl, pressure, flip, scale, curvature, fade;
    Rot R, inv;
    Iris(float time) : t(time) {
        opening = sm(49.205f, 50.59f, t);
        flare = gl((t - 50.762f) * 6.1f) + .68f * gl((t - 51.58f) * 9.66f);
        pressure = sm(50.77f, 52.526f, t);
        flip = ez(52.181f, 52.959f, t);
        aperture = wave(49.83f, 50.81f, 50.91f, 51.58f, t);
        pupil = .323f - .082f * aperture + .077f * pressure + .031f * sm(51.45f, 52.319f, t) - .203f * flip;
        curl = .0141f * opening + .044f * pressure;
        float angle = .219f * wave(49.51f, 50.85f, 50.96f, 51.823f, t);
        float pitch = -.109f * wave(49.8f, 51.09f, 51.48f, 52.39f, t);
        float roll = .013f + .148f * opening - .334f * pressure;
        R = rz(roll * (1 - flip)) * ry(angle + flip * (1.57005f)) * rx(pitch);
        inv = R.inv();
        curvature = .173f * (1 - flip);
        scale = 14.078f * (1 - .961f * sm(52.55f, 53.006f, t));
        fade = sm(52.984f, 52.847f, t);
    }
    V surface(float angle, float radius, float dz = 0) const {
        V p = cir(angle, radius) + Z * (curvature * (1 - sq(radius)) + dz * (1 - flip));
        return R * p * scale;
    }
    V hit(V o, V d) const {
        if (d.z >= -.000001f) return V{4, 4, 0};
        float distance = -o.z / d.z;
        V p = o + d * distance;
        if (p.len2() > 2.25f) return V{4, 4, 0};
        // Two fixed point corrections for the shallow corneal surface.
        for (int j = 0; j < 3; j++)
            p = o + d * (distance + curvature * (1 - sq(p.x) - sq(p.y)) / d.z);
        return p;
    }
    void render(Plate& plate, const Camera& cam, const Stage& stage) const {
        // The opening object is traced again inside the curved pupil. The
        // refraction, internal reflections and advancing cut are still live.
        float echo = wave(51.131f, 51.94f, 52.347f, 52.776f, t);
        float time = mix(4.587f, 5.699f, sm(51.139f, 52.64f, t));
        Stage mineral(time, stage.w, stage.quality, stage.device);
        if (echo > 0) {
            mineral.sand();
            mineral.light.turn = ry(mineral.light.rotate);
            mineral.commit();
        }
        static const Stroma atlas;
        V origin = inv * cam.eye / scale;
        float ink = wave(49.404f, 50.388f, 52.827f, 52.975f, t);
        float focus = cam.focal;
        V center = inv * cam.front * focus, dx = inv * cam.right, dy = inv * cam.up;
        float wavefront = sm(50.1f, 50.993f, t);
        float h = plate.h, w = plate.w;
        float cold = .75f + .25f * flare;
#pragma omp parallel for schedule(dynamic, 6)
        for (int j = 0; j < plate.h; j++)
            for (int i = 0; i < plate.w; i++) {
                V d = norm(center + dx * ((i + .5f - w * .5f) / h) + dy * ((h * .5f - j - .5f) / h));
                V p = hit(origin, d);
                float r = root(sq(p.x) + sq(p.y));
                if (r >= 1.243f) continue;
                float ang = atan2f(p.y, p.x);
                float u = (r - pupil) / (1 - pupil);
                float inner = r - pupil;
                float grain = ang + .009f * sin(ang * 5 + t) + curl * sinf(clamp(u, 0.f, 1.f) * pi) * .21f;
                V sample = atlas.field(grain, u);
                float brightness = sample.x;
                float scatter = sample.z;
                float caustic = sm(.63f, 1.44f, brightness);
                float split = .74f + .19f * cosf(ang * 4 + t * 1.4f) + .071f * cosf(ang * 17 - t * .82f);
                float ray = gl((u - 1.21f * wavefront + .095f) * 14.f) * sm(0, .019f, u) * sm(1, .81f, u);
                float advance = gl((u + .02f - .93f * pressure) * 21) * sm(0, .11f, u) * sm(1, .87f, u);
                float rim = g((inner + .001f) * 241);
                float outer = g((r - .974f) * 321);
                V warmCore = mix(ember, honey, .661f);
                V blueCore = mix(V{.016f, .196f, .273f}, cyan, .135f + .31f * flare);
                V color = mix(blueCore, warmCore, sat(sample.y * .88f + .128f * pressure));
                color = mix(color, frost, .184f * caustic);
                float gain = .252f + .173f * opening + .112f * pressure;
                float c = brightness * gain * (.36f + .596f * split);
                float shade = sm(-.011f, .024f, inner) * sm(1.f, .897f, r);
                color *= c * shade;
                color +=
                    mix(cyan, warm, sample.y) *
                    ((scatter * .68f + ray * .94f * brightness + advance * .488f * brightness) * shade);
                color += honey * ((rim * .927f + g(inner * 33) * .094f) * (1 + flare * 2 + flip * 3));
                color += frost * (outer * .146f + cold * .028f * g((r - .948f) * 29));
                // A strip and two softbox cards reflect off the convex window.
                V normal = norm({p.x * .558f, p.y * .558f, 1});
                V reflection = R * reflect(d, normal);
                float x = reflection.x + .33f * reflection.y + .34f - .59f * pressure;
                float y = reflection.y - .39f - .046f * sin(t * 2.1f);
                float highlight = rectLight(x, y, .097f, .218f, .05f);
                float slash = rectLight(x - .154f, y - .011f, .017f, .198f, .013f);
                float l = rectLight(reflection.x - .318f, reflection.y + .407f, .18f, .009f, .009f);
                float ref = sm(1.08f, .91f, r) * sm(.71f, 0, flip) * ink;
                float sheen = .051f * highlight + .184f * slash + .047f * l;
                V glint = frost * (ref * (sheen + g(x * 5.f) * g(y * 4) * .073f));
                float black = sm(.018f, -.01f, inner);
                V coat = mix(color, V{.001f, .0014f, .0021f}, black);
                if (echo > 0 && r < pupil + .029f && abs(p.x) < .407f) {
                    float depth = 0;
                    float size = .334f + .133f * sm(51.22f, 52.579f, t);
                    float lens = (1 + .8f * sq(r)) / size;
                    float u = (p.x + .011f * reflection.x) * lens, v = (p.y + .009f * reflection.y) * lens;
                    V reflected = mineral.trace(mineral.cam.eye, mineral.cam.dir(u, v), depth);
                    if (depth < 1.e13f)
                        coat += reflected * (echo * (.352f + .211f * gl((t - 52.38f) * 5.4f)));
                }
                coat += glint;
                float reveal =
                    sm(-.09f, .52f, opening - (.51f * u + .081f * sin(7 * ang)) * sm(50.72f, 50.11f, t));
                plate.at(i, j) += coat * (opening * reveal * fade);
            }
    }

    void fibers(Plate& plate, const Camera& cam) const {
        RNG rng{71723};
        float sweep = 1.22f * sm(49.33f, 50.66f, t);
        float blade = sm(52.675f, 52.927f, t);
        int n = 2160;
        for (int i = 0; i < n; i++) {
            float a = tau * i / n;
            float id = rng.f(), v = rng.f(), r = rng.f(), delta = rng.z();
            float type = sin(a * 11 + t * .3f) + .15f * sin(a * 61 + 3 * t);
            float amp = sm(-.18f, .81f, type + .512f * delta);
            float phase = rng.f() * tau;
            float origin = .321f + .082f * sin(9 * a) + .053f * sin(23 * a) + .067f * delta;
            V c = amp > .614f ? mix(ember, honey, .64f) : mix(cyan, frost, .44f);
            int span = 69;
            float start = .018f + .137f * pow4(r);
            float stop = .987f - .19f * sq(id);
            if (v > .87f) stop += .123f * v;
            float pulse = fract(.528f * t + v + delta * .14f);
            float load = (.18f + 1.52f * pow4(id)) * (.58f + .76f * amp) * opening * fade;
            V previous;
            for (int j = 0; j <= span; j++) {
                float u = mix(start, stop, float(j) / span);
                float gate = sm(-.1f, .077f, sweep - u - .079f * v);
                if (gate == 0) break;
                float active = g((u - pulse) * 49);
                float ridge = g((u - origin) * 21);
                float wiggle = .009f * sin(phase + u * 23) + .005f * sin(phase * 14 + u * 43.17f);
                float b = a + .012f * sin(5 * a + t) +
                          sinf(pi * u) * (.031f * delta + wiggle + curl * .33f) + .013f * ridge * delta;
                float y = mix(pupil, 1.f, u) + .007f * delta + .005f * sin(9 * a + u * 31.2f);
                V pt = plate.project(cam, surface(b, y, .031f * delta * (.31f + ridge)));
                float power = gate * load * sm(1.079f, .744f, u) * (.058f + .147f * ridge + .416f * active);
                V ink = mix(c, u > .53f ? frost : honey, sm(.699f, .08f, u));
                if (j > 0) plate.line(previous, pt, ink, power * (1 + flare * .75f));
                if (active > .81f && i % 3 == 0) {
                    plate.disk(pt, 1.23f + r, ink * (power * 2.34f));
                    if (i % 61 == 0) plate.filament(pt, 1.82f, ink * (power * 5), b);
                }
                if (i % 2 == 0 && j % 7 == 0) {
                    float intensity = pow4(randf(i * 191 + j)) * load * gate;
                    plate.disk(pt, 1.42f, ink * intensity);
                }
                previous = pt;
            }
        }
        // A loose corona detaches from the outside of the aperture,
        // carried inwards as the circular lattice turns edge-on.
        for (int i = 0; i < 13163; i++) {
            float a = tau * rng.f(), age = fract(rng.f() + t * (rng.f() * .13f + .19f));
            float r = rng.f(), v = rng.f();
            float dist = .964f + age * age * (.23f + 1.319f * r);
            float angle = a - .43f * age * deltaAngle(i);
            float z = .55f * age * rng.z();
            V p = plate.project(cam, surface(angle, dist, z));
            float power = sm(0, .219f, age) * sm(1, .44f, age) * opening * fade;
            V c = mix(frost, honey, r * .94f) * (power * (.091f + 1.53f * pow5(v)));
            plate.disk(p, .79f + v * .767f, c);
            if ((i % 439) == 0) plate.filament(p, 1.42f, c, angle);
        }
        if (blade > .0001f) {
            float power = blade;
            float h = plate.h;
            float sy = .051f * h + (1 - blade) * .81f * h;
            float sx = (.00198f + .021f * (1 - blade)) * h;
#pragma omp parallel for
            for (int j = 0; j < plate.h; j++)
                for (int i = 0; i < plate.w; i++) {
                    float x = i + .5f - plate.w * .5f, y = j + .5f - h * .5f;
                    float slit = sm(sx * .5f + .64f, sx * .5f - .64f, abs(x)) *
                                 sm(sy * .5f + .8f, sy * .5f - .8f, abs(y));
                    float ray = gl(x / (sx + 1)) * g(y / (sy * .619f));
                    plate.at(i, j) += warm * (power * (slit * 2.05f + ray * .614f));
                }
        }
    }
    static float deltaAngle(int id) { return randf(id * 247) * 2 - 1; }
};
} // namespace ocular
