#pragma once
#include "math.h"
namespace valley {
// Nested elevation tiles have a common origin in metres. The outer two
// rows blend into samples of the next coarser level. There are no skirts.
constexpr int L = 4, M = 1152, K = M + 1;
constexpr int stride[L] = {64, 16, 4, 1};
constexpr V crosslight{-.7602f, 0, -.64972f};
constexpr float sunAngle = .343f;
const V sunlight = norm(crosslight + Y * sunAngle);
struct Sample {
    float y = 0;     // relative to the surface of the lake
    float cover = 0; // moss and soft ground
    float ao = 0;
    float ridge = 0; // projected horizon in the direction of the Sun
};
struct Elevation {
    vector<Sample> data[L];
    float sample(int k, float x, float z) const {
        const float spacing = stride[k];
        float fx = clamp(x / spacing + M * .5f, 0.f, M - .01f);
        float fz = clamp(z / spacing + M * .5f, 0.f, M - .01f);
        int i = fx, j = fz;
        auto p = data[k].data() + i + j * K;
        return mix(mix(p[0].y, p[1].y, fx - i), mix(p[K].y, p[K + 1].y, fx - i), fz - j);
    }
    int pitch(float x, float z) const {
        float a = max(abs(x), abs(z));
        if (a < 576) return 3;
        if (a < 2304) return 2;
        if (a < 9216) return 1;
        return 0;
    }
    float get(float x, float z) const { return sample(pitch(x, z), x, z); }
    Sample ref(float x, float z) const {
        int k = pitch(x, z);
        return data[k][int(roundf(x / stride[k]) + M / 2) + K * int(roundf(z / stride[k]) + M / 2)];
    }
    void load() {
        FILE* f = fopen("build/valley.bin", "rb");
        if (!f) abort();
        for (int k = 0; k < L; k++) {
            data[k].resize(K * K);
            if (fread(data[k].data(), sizeof(Sample), K * K, f) != K * K) abort();
        }
        fclose(f);
    }
};
inline float hue(float x, float z) {
    return sm(-.7f, .48f,
              .43f * noise(x * .00117f, z * .002182f) + .69f * noise(x * .0041f + 48, z * .0033f) +
                  .26f * noise(x * .027f, z * .0191f));
}
} // namespace valley
