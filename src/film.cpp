#include "optics.h"
#include "post.h"
#include "space.h"
#include "dawn.h"
#include "material.h"
#include "scenes.h"
#include "letters.h"
void Stage::setup() {
    if (t < 16)
        room();
    else if (t < 25)
        orbit();
    else if (t < 52)
        energy();
    else if (t < 89)
        thermal();
    else if (t < 104)
        assembly();
    else if (t < 124)
        network();
    else
        forest();
    light.turn = ry(light.rotate);
    commit();
}
void Plate::overlay(const Stage& s) {
    heavens(*this, s);
    sceneEffects(*this, s);
    type(s);
}
static const V jitter[] = {{-.24f, .18f, 0}, {.24f, -.18f, 0}, {-.36f, -.31f, 0},  {.36f, .31f, 0},
                           {.04f, -.42f, 0}, {-.04f, .42f, 0}, {.455f, -.035f, 0}, {-.455f, .035f, 0}};
int main(int argc, char** argv) {
    if (argc < 6) {
        fprintf(stderr, "film WIDTH FIRST END STEP SAMPLES [SHUTTER]\n");
        return 1;
    }
    int w = atoi(argv[1]), h = w * 9 / 16, start = atoi(argv[2]), end = atoi(argv[3]), step = atoi(argv[4]),
        samples = atoi(argv[5]);
    float shutter = argc > 6 ? atof(argv[6]) : .41f;
    if (w < 256 || w % 16 || start < 0 || step < 1 || end > 3744 || samples < 1 || samples > 64) return 2;
    auto dev = rtcNewDevice("threads=4");
    if (!dev) return 3;
    double st = omp_get_wtime();
    int nextFrame = 7;
    const bool selected = argc > 7;
    for (int frame = start; frame < end;
         frame = selected ? (nextFrame < argc ? atoi(argv[nextFrame++]) : end) : frame + step) {
        double before = omp_get_wtime();
        Plate result(w, h);
        int n = samples;
        vector<unsigned char> rgb;
        int primitives = 0;
        for (int j = 0; j < n; j++) {
            float offset = n == 1 ? 0 : shutter * ((j + .5f) / n - .5f);
            Stage s((frame + .5f + offset) / 24.f, w, samples > 1 || w > 1100, dev);
            s.param[24] = float(j);
            s.param[25] = float(samples);
            s.setup();
            primitives = s.faces.size();
            V jtr = n == 1 ? V{} : jitter[j % 8];
            Plate pass(w, h);
            if (!s.param[30]) {
                pass.shade(s, jtr.x, jtr.y);
                pass.lens(s);
            } else
                fill(pass.z.pix.begin(), pass.z.pix.end(), inf);
            pass.overlay(s);
            float weight = 1.f / n;
            if (n > 8) weight *= 1.f - .64f * cosf(tau * ((j + .5f) / n));
#pragma omp parallel for schedule(static)
            for (size_t i = 0; i < pass.pix.size(); i++)
                result.pix[i] += pass.pix[i] * weight;
            if (j == n - 1) rgb = result.grade(s, frame);
        }
        if (fwrite(rgb.data(), 1, rgb.size(), stdout) != rgb.size()) return 4;
        double now = omp_get_wtime();
        if ((frame - start) % (step * 12) == 0 || frame + step >= end || end - start < 24 || selected)
            fprintf(stderr, "frame %04d %6.2fs %8d tri %.3fs/frame  %.1fs elapsed\n", frame, frame / 24.,
                    primitives, now - before, now - st);
    }
    rtcReleaseDevice(dev);
}
