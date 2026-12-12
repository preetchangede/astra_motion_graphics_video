#pragma once
#include "stage.h"
namespace engine {
constexpr float spacing = 16.04f, gap = 2.839f, aisle = 34.f, rail = 3.0f, ceiling = 24.133f;
// A distant accelerator uses orthographic plates traced from the same
// hero model. Prefilter in radiance space to keep the fine fins stable.
struct Relief {
    vector<Grid<V>> levels;
    void init(Stage& s, int w, int h, V origin, V l, V v, V front) {
        levels.emplace_back(w, h);
#pragma omp parallel for schedule(dynamic, 5)
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++) {
                V p = origin + l * ((i + .5f) / w - .5f) + v * ((j + .5f) / h - .5f);
                float depth;
                V c = s.trace(p, front, depth);
                levels[0].at(i, j) = depth > 1.e9f ? V(.001f) : c;
            }
        while (min(w, h) > 6) {
            w /= 2;
            h /= 2;
            levels.emplace_back(w, h);
            levels.back().down(levels[levels.size() - 2]);
        }
    }
    V sample(float u, float v, int i) const {
        const Grid<V>& m = levels[i];
        return m.get(sat(u) * (m.w - 1), sat(v) * (m.h - 1));
    }
    V read(float u, float v, float scale) const {
        float lod = clamp(log2f(.58f + scale * .681f), 0.f, levels.size() - 1.001f);
        int i = lod;
        return mix(sample(u, v, i), sample(u, v, i + 1), lod - i);
    }
};
struct Imprint {
    Relief top, front, side;
    Imprint(RTCDevice dev) {
        Stage s(36.73f, 960, 1, dev);
        s.compute();
        s.light.turn = ry(s.light.rotate);
        s.commit();
        top.init(s, 896, 368, {0, 6, 0}, X * 14.8f, Z * 6.07f, -Y);
        front.init(s, 896, 144, {0, .386f, 6}, X * 14.8f, Y * 2.449f, -Z);
        side.init(s, 368, 144, {11, .386f, 0}, Z * 6.07f, Y * 2.449f, -X);
    }
};
inline const Imprint& product(RTCDevice dev) {
    static const Imprint art(dev);
    return art;
}
// A pair of light fronts passes over the racks in opposite directions.
inline float power(float t, float col, float row) {
    float from = 38.05f + .087f * abs(col) + .025f * abs(row);
    float burst = gl((t - from) * 8);
    float next = 39.67f + .104f * col + .022f * row;
    float chase = gl((col - 6.6f + 17.74f * (t - 40.213f) - row * .234f) * .73f);
    float rush = gl((col - 12.3f + 18.62f * (t - 40.983f) + row * .166f) * .67f);
    return burst + .25f * gl((t - from - .246f) * 11) + gl((t - next) * 10) + 1.3f * chase + 1.4f * rush;
}
inline V blade(const Stage& s, V p, V uv, V n, float distance, Mat m) {
    const auto& art = product(s.device);
    float scale = distance * 56 / (s.h * s.cam.focal);
    float u = uv.x / 14.8f + .5f, v = uv.y / 2.449f + .5f, w = uv.z / 6.07f + .5f;
    float col = roundf(p.x / spacing), row = roundf(p.y / gap);
    float t = s.t;
    float r = randf(int(row + 101 * col) + 25722);
    float fire = power(t, col, row);
    float edge = sm(37.63f, 38.934f, t);
    V c;
    if (n.y > .7f) {
        c = art.top.read(u, w, scale);
        float wave = gl((p.x * .38f + p.z - 68 * (t - 37.5f)) * .081f);
        c = c * (.56f + .34f * r + .58f * wave) + frost * (.048f * wave);
        c *= 1 - .696f * edge;
        c += cyan * (fire * .067f);
    } else if (abs(n.x) > .69f)
        c = art.side.read(w, v, scale) * .71f;
    else if (abs(n.z) > .66f) {
        c = art.front.read(u, v, scale);
        float unit = uv.x + .094f;
        float line = gl((uv.y - .6f) / (.035f + .0104f * scale)) * sm(5.3f, 4.9f, abs(unit));
        float plate = sm(.49f, .47f, abs(u - .5f)) * sm(.46f, .41f, abs(v - .5f));
        float grill = sm(.52f, .76f, ::tri(uv.x * 5)) * sm(.55f, .82f, ::tri(uv.y * 6)) * sm(25, 5, scale);
        float channel = sm(.025f, .001f, abs(v - .204f));
        float socket = sm(5.9f, 5.7f, abs(unit)) * sm(.365f, .331f, abs(uv.y + .295f));
        float flick = randf(int(floorf(u * 24)) + int(floorf(t * 7)) + int(row * 23 + col * 31));
        float leds =
            gl((::tri(uv.x * 1.37f) - 1) * 3.41f) * gl((uv.y + .69f) * 9.2f) * sm(5.31f, 4.83f, abs(unit));
        V machined =
            frost * ((.008f + .065f * (1 - plate) + .016f * grill - .005f * socket + .03f * channel) *
                     (.51f + .48f * r));
        c = mix(c, machined, .96f * edge);
        c += cyan * (line * (.087f + fire * 6.9f + .31f * r)) * edge;
        c += mix(cyan, honey, sm(.84f, .92f, flick)) * (leds * (.16f + 1.02f * sq(flick) + fire) * edge);
        c += frost * (.4f * gl((abs(uv.x) - 6.67f) * 13) * sm(1.f, .61f, abs(uv.y)) * edge);
    } else
        c = {.008f, .012f, .017f};
    float dist = distance * s.light.haze;
    float attenuation = g(dist);
    return mix(s.light.fogColor, c, attenuation) * m.b;
}
void corridor(Stage& s);
void fleet(Stage& s) {
    float t = s.t;
    if (t < 36.82f) return;
    product(s.device);
    float open = ez(36.82f, 38.71f, t);
    float stand = ez(37.18f, 38.88f, t);
    float pack = ez(37.7f, 38.888f, t);
    float lens = ez(39.1f, 40.21f, t);
    float roll = -.23f + .604f * ez(36.88f, 38.05f, t) - .394f * ez(37.87f, 38.92f, t);
    float H = expf(lab::path(t, {{36.82f, 2.404f, .02f},
                                 {37.17f, 2.493f, .84f},
                                 {37.92f, 3.711f, 2.38f},
                                 {38.62f, 5.072f, .621f},
                                 {38.91f, 5.192f, -.1f},
                                 {39.26f, 4.907f, -2.42f},
                                 {39.797f, 3.125f, -1.37f},
                                 {40.32f, 3.011f, .13f}}));
    float phase = 1.191185f + .52f * ez(36.82f, 38.06f, t) - .1396f * ez(38.06f, 38.96f, t);
    float angle = 1.119f * (1 - stand);
    float distance = H * (1.831f - .327f * open - .554f * lens);
    V arm = xz(phase, cosf(angle)) + Y * sinf(angle);
    V target = Y * .289f;
    V eye = target + arm * distance;
    float travel = lab::path(
        t, {{39.26f, 0, 0}, {39.7f, 4, 26}, {40.34f, 34, 69}, {41.18f, 117, 124}, {42, 251, 177}});
    float turn = ez(39.42f, 40.34f, t);
    float tilt = sin(t * 3.6f + .27f);
    eye.x += travel;
    eye.z = mix(eye.z, rail + aisle * .5f + 2.13f * tilt, ez(39.53f, 39.936f, t));
    eye.y += -6.56f * ez(39.17f, 39.97f, t) + 10.33f * ez(40.04f, 41.87f, t);
    V heading = norm(mix(-arm, V{.995f, .08f * tilt, .091f * sin(t * 2.9f)}, turn));
    float aimroll =
        roll - .337f * wave(39.2f, 39.93f, 40.01f, 40.8f, t) + .15f * wave(40.17f, 41.13f, 41.29f, 42, t);
    float settle = ez(41.12f, 41.967f, t);
    eye.y = mix(eye.y, 3.926f, settle);
    eye.z = mix(eye.z, 20.f, settle);
    heading = norm(mix(heading, X, settle));
    s.cam.aim(eye, eye + heading * distance, H, aimroll * (1 - settle));
    s.cam.aperture = 13 - 8 * open + 5 * turn;
    s.light.haze = .0038f * open + .0057f * turn;
    s.light.fogColor = {.002f, .0079f, .013f};
    s.bloom = .171f + .079f * pack;
    s.exposure = .841f + .072f * stand;
    s.param[17] = travel;
    s.param[18] = turn;
    int across = 2 + int(H * .092f);
    if (t > 39.34f) across = max(6, across);
    int ya = min(54, 4 + int(H / (gap * (2.f - .91f * pack))));
    int col0 = roundf(eye.x / spacing);
    bool room = t > 39.785f;
    if (room) ya = 8;
    for (int side = 0; side <= (room ? 1 : 0); side++) {
        for (int i = col0 - across; i <= col0 + across + (room ? 21 : 0); i++)
            for (int j = -ya; j <= ya; j++) {
                if (side == 0 && i == 0 && j == 0 && t < 38.21f) continue;
                float d = sqrtf(i * i + j * j);
                float emergence = ez(36.874f + .048f * sqrtf(d), 37.55f + .028f * sqrtf(d), t);
                float y = j * (gap + .82f * (1 - stand));
                float z = -j * (1 - pack) * 7.64f;
                V p = {i * spacing * (1 + .88f * (1 - emergence)), .385f + y,
                       z * (1.77f - .77f * emergence)};
                if (side) p.z = aisle + 2 * rail;
                if (t < 38.73f) p.y -= 2.26f * (1 - emergence);
                float early = sm(36.82f, 37.27f, t);
                V q = s.cam.project(p);
                if (q.z < .01f || abs(q.x) > 1.02f + 15 / q.z || abs(q.y) > .648f + 10 / q.z) continue;
                s.push(p);
                s.box({}, {14.8f, 2.449f, 6.07f}, {Ghost, {.02f, .025f, .03f}, .3f, 1, early});
                s.pop();
            }
    }
    corridor(s);
}
void corridor(Stage& s) {
    float t = s.t;
    if (t < 38.876f) return;
    float gate = sm(38.876f, 39.589f, t);
    int from = roundf(s.cam.eye.x / spacing);
    float turn = s.param[18];
    int n = t < 39.5f ? 22 : 7;
    bool room = t > 39.785f;
    // Face rails come forward to bind seventeen blades into each cabinet.
    for (int k = 0; k <= (room ? 1 : 0); k++) {
        float d = k ? -1.f : 1.f;
        float z = k ? rail + aisle : rail;
        for (int i = from - n; i < from + (room ? 24 : n); i++) {
            float x = spacing * (i + .5f);
            float position = z + d * (gate * 1.29f - .89f);
            float h = room ? 48.27f : 221.f;
            s.box({x, 0, position - .69f * d}, {1.113f, h, 1.41f}, obsidian, .064f);
            s.box({x, 0, position}, {.424f, h, .225f}, graphite, .041f);
            s.box({x - .31f, 0, position + .039f * d}, {.117f, h, .107f}, moly, .018f);
            s.box({x + .31f, 0, position + .039f * d}, {.12f, h, .107f}, moly, .018f);
            if (t < 39.32f) continue;
            bool near = abs(i - from) < 5;
            for (int j = -4; j <= 4; j++) {
                float y = j * 5.684f;
                float powerup = gl((i + .24f * j - (t - 39.789f) * 10.1f) * .74f);
                V tint = i % 5 ? frost : warm;
                s.box({x, y, position + d * .117f}, {.129f, 5.59f, .072f}, obsidian);
                s.box({x, y, position + d * .168f}, {.071f, 5.23f, .052f},
                      glow((tint * .46f + cyan * (powerup * 3.7f)) * (gate * (i % 3 ? .716f : 1.45f))));
                if (near) {
                    for (float sign : {-.38f, .38f}) {
                        s.box({x + sign, y + .64f, position - .05f * d}, {.167f, 1.39f, .71f}, graphite,
                              .038f);
                        s.box({x + sign, y + .64f, position + .31f * d}, {.132f, 1.194f, .121f}, nickel,
                              .02f);
                    }
                }
            }
            if (!room) continue;
            s.box({x - spacing * .5f, 0, z - 7 * d}, {spacing - .165f, 48.57f, 6.74f}, obsidian);
            for (int sign : {-1, 1}) {
                float y = sign * (ceiling - .81f);
                s.box({x - spacing * .5f, y, z}, {spacing - 1, 1.7f, 1.96f}, graphite, .075f);
                s.box({x - spacing * .5f, y, z + d * 1.163f}, {spacing - 1, .34f, .42f}, moly, .068f);
                s.box({x - spacing * .5f, y + .12f, z + d * 1.393f}, {spacing - 1.5f, .073f, .04f},
                      glow(frost * .51f));
            }
            if (near) {
                for (int j = -7; j <= 7; j++) {
                    s.box({x - spacing * .5f, .385f + (j + .5f) * gap, z}, {14.766f, .35f, 1.12f}, graphite,
                          .048f);
                    s.box({x - spacing * .5f, .396f + (j + .5f) * gap, z + d * .576f},
                          {14.56f, .067f, .052f}, moly);
                }
            }
        }
    }
    if (!room) return;
    s.light.rim = frost * .19f;
    s.light.fill = frost * .56f;
    s.light.key = mix(warm, frost, .53f) * .6f;
    s.light.low = {.006f, .024f, .041f};
    s.light.intensity = .216f;
    s.light.dark = .019f;
    s.light.shadow = .66f;
    s.light.bounce = .852f;
    s.ao = .811f;
    s.bloom = .264f;
    s.halation = .061f;
    s.cam.aperture = 7;
    s.light.haze = .0055f + turn * .0011f;
    s.light.fogColor = {.001f, .006f, .009f};
    const Mat deck = {Window, {.079f, .113f, .127f}, .17f};
    float mid = rail + aisle * .5f;
    s.box({s.cam.eye.x + 117, -ceiling - .294f, mid}, {580, .59f, aisle + 4}, deck);
    s.box({s.cam.eye.x + 117, ceiling + .339f, mid}, {580, .71f, aisle + 5}, obsidian);
    for (int b : {-1, 1}) {
        for (int j = 0; j < 4; j++) {
            float z = mid + b * (11.f + .67f * j);
            s.link({from * spacing - 85, ceiling - 2, z}, {from * spacing + 337, ceiling - 2, z}, .293f,
                   j % 2 ? graphite : moly, 10);
            s.box({from * spacing + 117, -ceiling + .086f, z}, {483, .067f, .098f},
                  j == 2 ? glow(cyan * .66f) : moly);
        }
        for (int j = 0; j < 3; j++) {
            float z = mid + b * (6.2f + .38f * j);
            s.box({from * spacing + 117, ceiling - 1.49f, z}, {466, .44f, .276f}, j == 0 ? moly : graphite,
                  .028f);
            s.box({from * spacing + 117, -ceiling + .013f, z}, {466, .042f, .035f}, graphite);
        }
    }
    for (int i = from - 4; i <= from + 22; i++) {
        float x = i * spacing;
        float light = gl((x - s.cam.eye.x - 51) * .071f);
        s.box({x, ceiling - 1.07f, mid}, {.71f, 2.12f, aisle}, sleek, .11f);
        s.box({x, ceiling - 2.24f, mid}, {1.97f, .64f, aisle - .62f}, graphite, .083f);
        s.box({x, ceiling - 2.58f, mid}, {1.457f, .17f, aisle - 3.4f}, moly, .033f);
        s.box({x, -ceiling + .014f, mid}, {.116f, .049f, aisle}, moly);
        s.box({x + spacing * .5f, -ceiling + .014f, mid}, {.038f, .041f, aisle}, graphite);
        for (int b : {-1, 1}) {
            s.box({x, ceiling - 2.687f, mid + b * 9.7f}, {.486f, .163f, 8.41f},
                  glow(frost * (2.82f + light)));
            s.box({x + .61f, ceiling - 2.61f, mid + b * 9.7f}, {.072f, .091f, 8.41f}, glow(cyan * .618f));
            s.box({x + spacing * .5f, ceiling - 1.39f, mid + b * 3.71f}, {spacing - .08f, .28f, 3.87f},
                  moly, .041f);
            if (i % 2 == 0) {
                s.box({x + spacing * .5f, ceiling - 1.566f, mid + b * 3.31f},
                      {spacing - 2.87f, .117f, .406f}, glow(warm * 1.61f));
            }
            for (int j = 0; j < 12; j++) {
                s.box({x + .77f + j * 1.249f, -ceiling + .05f, mid + b * 14.49f}, {.47f, .092f, 2.37f},
                      graphite);
            }
        }
    }
}
} // namespace engine
