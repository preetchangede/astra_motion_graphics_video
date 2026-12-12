#include "optics.h"
#include "post.h"
#include "mineral.h"
#include "silicon.h"
#include "fab.h"
#include "logic.h"
#include "compute.h"
#include "neural.h"
#include "surfaces.h"
#include "type.h"
void Stage::setup() {
    if (t < 7.8f)
        sand();
    else if (t < 21.5f)
        silicon();
    else if (t < 30.5f)
        fab();
    else if (t < 42)
        compute();
    else if (t < 53)
        intelligence();
    light.turn = ry(light.rotate);
    commit();
}
void Plate::overlay(const Stage& s) {
    if (s.chapter == 1) sparks(s);
    if (s.t > 8.4f && s.t < 13.27f) {
        RNG rn{9213};
        float gate = wave(8.4f, 9.8f, 11.62f, 13.27f, s.t);
        for (int i = 0; i < 1860; i++) {
            float u = fract(rn.f() + s.t * rn.range(.32f, 1.27f)), v = rn.f();
            float age = sin(u * pi);
            float size = .38f + 1.74f * pow4(v);
            float ang = rn.f() * tau + s.t * .83f + u * .43f;
            V loc = xz(ang, .54f + rn.f() * 2.69f + .17f * u) + Y * (u * (.16f + 1.6f * pow4(rn.f())));
            V p = project(s.cam, loc);
            if (p.x < 0 || p.y < 0 || p.x >= w || p.y >= h || p.z > z.at(p.x, p.y)) continue;
            float f = 1 + abs(1 - s.cam.focus / p.z) * 5;
            V c = honey * (gate * sq(age) * (.37f + 1.37f * v) / (f * f));
            disk(p, size * f, c);
            if (i % 17 == 0) disk(p, size * f * 4, c * .062f);
        }
    }
    siliconprint::reprint(*this, s);
    if (s.t >= 39.766f && s.t < 42) {
        V van = project(s.cam, s.cam.eye + X * 235);
        float a = sm(39.79f, 40.23f, s.t);
        float flash = gl((s.t - 40.448f) * 9) + gl((s.t - 41.186f) * 9);
#pragma omp parallel for schedule(static)
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++) {
                float dx = (i - van.x) / h, dy = (j - van.y) / h;
                float r = sq(dx) + sq(.73f * dy);
                float atmospheric = .084f / (1 + 124 * r) + .36f / sq(1 + 683 * r);
                float lift = flash * .019f * gl(dy * 3) * sm(.07f, .61f, abs(dx));
                at(i, j) += mix(cyan, frost, .29f) * ((atmospheric + lift) * a);
            }
    }
    if (s.chapter >= 4) neurons(s);
}
static const V jitter[] = {{-.22f, .18f, 0}, {.22f, -.18f, 0}, {-.36f, -.31f, 0},  {.36f, .31f, 0},
                           {.04f, -.42f, 0}, {-.04f, .42f, 0}, {.455f, -.035f, 0}, {-.455f, .035f, 0}};
int main(int argc, char** argv) {
    if (argc < 6) {
        fprintf(stderr, "film WIDTH FIRST END STEP SAMPLES [SHUTTER]\n");
        return 1;
    }
    int w = atoi(argv[1]), h = w * 9 / 16, start = atoi(argv[2]), end = atoi(argv[3]), step = atoi(argv[4]),
        samples = atoi(argv[5]);
    float shutter = argc > 6 ? atof(argv[6]) : .38f;
    if (w < 256 || w % 16 || start < 0 || step < 1 || end > 1800 || samples < 1 || samples > 64) return 2;
    auto dev = rtcNewDevice("threads=4");
    if (!dev) return 3;
    double startTime = omp_get_wtime();
    for (int frame = start; frame < end; frame += step) {
        double before = omp_get_wtime();
        Plate result(w, h);
        int n = frame >= 1590 ? 1 : samples;
        vector<unsigned char> rgb;
        int primitives = 0;
        for (int j = 0; j < n; j++) {
            float offset = n == 1 ? 0 : shutter * ((j + .5f) / n - .5f);
            Stage s((frame + offset) / 30.f, w, samples > 1, dev);
            if (frame >= 1590) {
                result.type(s.t);
                rgb.resize(w * h * 3);
                for (size_t i = 0; i < result.pix.size(); i++) {
                    V a = result.pix[i];
                    for (int c = 0; c < 3; c++)
                        rgb[3 * i + c] = sat(a[c]) * 255 + .5f;
                }
                break;
            }
            s.setup();
            primitives = s.faces.size();
            V jtr = n == 1 ? V{} : jitter[j % 8];
            Plate pass(w, h);
            pass.shade(s, jtr.x, jtr.y);
            pass.lens(s);
            pass.overlay(s);
            // A tapered shutter keeps the bright, moving edges of the digits
            // legible through the fastest portion of the rack-to-matrix turn.
            float weight = 1.f / n;
            if (n > 8) weight *= 1.f - .74f * cosf(tau * ((j + .5f) / n));
#pragma omp parallel for schedule(static)
            for (size_t i = 0; i < pass.pix.size(); i++)
                result.pix[i] += pass.pix[i] * weight;
            if (j == n - 1) rgb = result.grade(s, frame);
        }
        if (fwrite(rgb.data(), 1, rgb.size(), stdout) != rgb.size()) return 4;
        double now = omp_get_wtime();
        if ((frame - start) % (step * 10) == 0 || frame + step >= end || end - start < 24)
            fprintf(stderr, "frame %04d  %6.2fs  %8d tri  %.3fs/frame  %.1fs elapsed\n", frame, frame / 30.,
                    primitives, now - before, now - startTime);
    }
    rtcReleaseDevice(dev);
}
