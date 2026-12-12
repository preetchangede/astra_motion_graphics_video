#pragma once
#include "math.h"
namespace valley {
// C1 camera splines. The first dimension is clock time, the third is
// velocity in the same units per second. Work in log space for scale.
struct Mark {
    float t, v, d;
};
inline float spline(float t, initializer_list<Mark> keys) {
    auto a = *keys.begin();
    for (auto b : keys) {
        if (t <= a.t) return a.v;
        if (t < b.t) {
            float dt = b.t - a.t, u = (t - a.t) / dt;
            return mix(a.v, b.v, st(u)) + dt * (a.d * sq(1 - u) * u - b.d * sq(u) * (1 - u));
        }
        a = b;
    }
    return a.v;
}
struct Position {
    V eye, aim, hot;
    float h, down, roll;
};
inline Position trajectory(float t, float base) {
    float q = spline(t, {{124, 10.157f, -.051f},
                         {126.6f, 10.0739f, -.034f},
                         {128.1f, 9.804f, -.451f},
                         {130, 8.111f, -.981f},
                         {132.55f, 6.638f, -.338f},
                         {134, 6.17f, -.51f},
                         {136.6f, 5.19f, -.18f},
                         {138.14f, 4.94f, -.31f},
                         {140, 4.18f, -.272f},
                         {142.12f, 3.663f, -.096f},
                         {143.62f, 3.636f, .16f},
                         {145.24f, 4.226f, .48f},
                         {147.25f, 5.866f, .38f}});
    float h = expf(q);
    float yaw = spline(t, {{124, -.394f, .06f},
                           {127, -.198f, .09f},
                           {131, .62f, .18f},
                           {133, .86f, .062f},
                           {134.63f, .89f, .081f},
                           {137.6f, 1.61f, .18f},
                           {140.1f, .852f, -.214f},
                           {144, .226f, -.128f},
                           {147, -.217f, 0}});
    float down = spline(t, {{124, 1.521f, -.019f},
                            {127.13f, 1.417f, -.099f},
                            {130.62f, .268f, -.113f},
                            {132.4f, .171f, .009f},
                            {133.803f, .32f, .279f},
                            {136.81f, 1.295f, -.033f},
                            {139.57f, .354f, -.162f},
                            {142.64f, .213f, -.013f},
                            {144.09f, .227f, .121f},
                            {146.33f, .61f, 0}});
    float roll = spline(t, {{124, 0, 0},
                            {127.4f, -.054f, -.039f},
                            {129.46f, -.164f, .007f},
                            {131.73f, .013f, .027f},
                            {134, 0, .0f},
                            {136.51f, -.068f, 0},
                            {139.74f, .014f, -.008f},
                            {142, 0, 0}});
    float focal = spline(t, {{124, 2.86f, -.184f},
                             {127, 2.32f, -.4f},
                             {130.94f, 1.15f, -.028f},
                             {133.2f, 1.469f, .23f},
                             {136, 1.713f, -.08f},
                             {139.45f, 1.446f, .097f},
                             {143, 1.953f, .132f},
                             {147, 2.45f, .013f}});
    V hot{0, base + 11, 0};
    V body = ry(yaw) * rx(-down) * Z;
    float landscape = sm(134.36f, 130.77f, t);
    float easting = -1020.f * sm(130.84f, 127.281f, t);
    float nx = spline(t, {{124, 0, 0},
                          {128, .03f, .0f},
                          {131, -.08f, -.035f},
                          {133.1f, -.104f, 0},
                          {135.48f, -.014f, .07f},
                          {138.9f, .014f, -.03f},
                          {142.73f, -.167f, .016f},
                          {145.66f, 0, 0}});
    float ny = spline(t, {{124, .019f, 0},
                          {127, .016f, -.008f},
                          {130.89f, .041f, .081f},
                          {132.27f, .123f, .022f},
                          {135.62f, .024f, -.013f},
                          {138.3f, .008f, .011f},
                          {140.7f, .066f, .017f},
                          {143.41f, .063f, -.021f},
                          {145.71f, .015f, -.016f},
                          {146.36f, 0, 0}});
    V left = norm(cross(Y, body));
    V aim = hot + X * easting + left * (nx * h) + cross(body, left) * (ny * h) +
            V{0, 0, -.048f * h * landscape};
    V eye = aim + body * (h * focal);
    return {eye, aim, hot, h, down, roll};
}
} // namespace valley
