#include "../src/relief.h"
using namespace valley;
namespace {
float lake(float z) {
    return -1280.f + 1236 * sinf(z * .00068f + .18f) + 680 * sinf(z * .00116f - .27f) -
           1293 * sinf(z * .00027f + .39f) + 252 * sinf(z * .002719f - 1.46f) +
           163 * noise(z * .00291f, 6.541f);
}
float form(float x, float z) {
    // Make a drainage basin, then shear and displace the folds above it.
    float nx = x + 478 * fb2(x * .00083f + 3, z * .00068f, 5);
    float nz = z + 355 * fb2(x * .000731f + 45, z * .000729f, 5);
    float channel = nx - lake(nz);
    float bend = 260 * noise(x * .000218f, z * .000304f);
    float sub = abs(.47f * nx + nz * 1.002f + 7194 + 832 * sin(nx * .0012f) + bend * .63f);
    float arm = abs(nx * .713f - nz * .429f - 8374 + 1311 * sin(nz * .000973f) - .91f * bend);
    float width = 237 + 189 * noise(nx * .000449f + 5, nz * .000313f + 9) +
                  581 * gl((nz - 6498) * .000462f) + 793 * gl((nz + 9809) * .000287f);
    float side = abs(channel) - max(73.f, width);
    float valley = min(side, min(sub * (1 + 2.5f * sm(-2000, 7311, nx)), arm + 770));
    float coast = sm(-260, 329, valley);
    float altitude = sm(-620, 6558, valley);
    float scale = sm(200, 2552, abs(channel - 1721) + abs(z) * .44f);
    float q = .46f * fb2(nx * .000154f + 7.637f, nz * .000137f + 4.8f, 5);
    float p = (nx + nz * .71f) * .000208f + 1.73f + q;
    float v = (nz - nx * .71f) * .000138f + 11.28f - q;
    float l = 0, w = .65f, factor = .87f;
    for (int i = 0; i < 8; i++) {
        float k = 1 - abs(noise(p, v));
        k *= k * factor;
        l += w * k;
        factor = min(1.f, k * 1.773f);
        float tmp = p;
        p = p * 1.47f + v * 1.377f;
        v = v * 1.47f - tmp * 1.377f + 32.278f;
        w *= .482f;
    }
    float mountain = 151.f + 2446 * l + 356 * fb2(nx * .000796f, nz * .000381f);
    float hill = 259 + 126 * fb2(x * .0019f + 27, z * .002117f + 41, 6) +
                 70 * fb2(x * .000798f, z * .000396f + 21, 5);
    hill += 37.47f * sin((x * 1.376f + .847f * z) * .00583f + .782f * noise(x * .00392f, z * .0031f));
    hill = mix(hill, 196.f + 148 * fb2(x * .001405f + 7, z * .001182f + 3), scale);
    float shore = 28.1f + 29.91f * fb2(x * .0056f + 19, z * .004112f + 24, 7);
    float h = sm(-67, 1790, valley) * hill + altitude * (mountain * (.43f + .663f * scale));
    h += mix(-52.f, shore, coast) + 7.418f * fb2(x * .01981f + 1.81f, z * .01561f - 7.91f, 5);
    // Preserve a gap for the low sun and a sheltered saddle near the lookout.
    float crib = gl((x * .76f + .6497f * z) * .00141f) * gl((.65f * x - .76f * z) * .00171f);
    float ledge = 307.f - .112f * x + .061f * z + 14.9f * fb2(x * .005276f + 22, z * .00741f + 7, 6) +
                  1.93f * fb2(x * .0737f, z * .052f + 4);
    h = mix(h, ledge, crib);
    float flood = sm(-76, 105, side) * sm(-59, 476, sub);
    return h * flood - 63 * (1 - flood);
}
} // namespace
int main() {
    Elevation map;
    for (int k = 0; k < L; k++) {
        int d = stride[k];
        auto& pts = map.data[k];
        pts.resize(K * K);
#pragma omp parallel for schedule(static)
        for (int j = 0; j < K; j++)
            for (int i = 0; i < K; i++) {
                float x = (i - M / 2) * d, z = (j - M / 2) * d;
                float a = form(x, z);
                if (k) {
                    float edge = min({i, j, M - i, M - j}) * 1.f;
                    if (edge < 23) a = mix(map.sample(k - 1, x, z), a, sm(0, 23, edge));
                }
                pts[j * K + i].y = a;
            }
        fprintf(stderr, "Land at %d m spacing. Centre %.1f metres\n", d, map.sample(k, 0, 0));
    }
    FILE* f = fopen("build/valley.bin", "wb");
    if (!f) return 2;
    for (int k = 0; k < L; k++) {
        float d = stride[k];
        auto& pts = map.data[k];
#pragma omp parallel for schedule(dynamic, 12)
        for (int j = 0; j < K; j++)
            for (int i = 0; i < K; i++) {
                float x = (i - M / 2) * d, z = (j - M / 2) * d;
                Sample& p = pts[j * K + i];
                float h = max(0.f, p.y);
                float cover = .527f + .126f * fb2(x * .0052f, z * .0051f + 43) +
                              .247f * fb2(x * .00126f + 7, z * .00114f + 54, 6) +
                              .16f * noise(x * .032f, z * .032f);
                float m = -10;
                for (float dist = d * 2; dist <= 26000; dist = dist * 1.1721f + 1.516f) {
                    float xx = x + crosslight.x * dist, zz = z + crosslight.z * dist;
                    float a = (max(0.f, map.get(xx, zz)) - h - .31f) / dist;
                    m = max(a, m);
                }
                float occ = 0;
                for (int dir = 0; dir < 8; dir++) {
                    V a = cir(dir * tau / 8);
                    float slope = 0;
                    for (float r = d * 2; r < 5011; r = r * 3.31f) {
                        slope = max(slope, (max(0.f, map.get(x + a.x * r, z + a.y * r)) - h) / r);
                    }
                    occ += sat(.887f * slope);
                }
                p.cover = sat(cover);
                p.ao = 1 - .913f * occ / 8;
                p.ridge = m;
            }
        auto p = pts[M / 2 + M / 2 * K];
        fprintf(stderr, "LOD %d   Cover %.3f visibility %.3f horizon %.3f\n", k, p.cover, p.ao, p.ridge);
        if (fwrite(pts.data(), sizeof(Sample), pts.size(), f) != pts.size()) return 1;
    }
    fclose(f);
}
