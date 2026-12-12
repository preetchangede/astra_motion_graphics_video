#pragma once
#include "space.h"
void Stage::orbit() {
    chapter = 2;
    float q = t - 16, k = q / 9.f;
    float d = 1.09418f + .074f * sm(5, 13, q);
    float f = 1.17f - .18f * k;
    float angle = asinf(1 / d) - .54f + .585f * easeOut(-.51f, 10, q);
    float roll = -.26f + .295f * k;
    float longitude = .11f + q * .0168f;
    float h = t - 23.f;
    V sun = rx(asinf(1 / d) + .058f * h) * norm(V{.184f - .025f * h, 0, -1});
    planet.set(w, f, d, angle, roll, longitude, .655f, .14f, sun);
    planet.stars = .74f * sm(24, 21, t);
    planet.starRoll = -.26f + q * .021f;
    planet.flash = sm(22.79f, 23.21f, t) *
                   (1 + .81f * gl(h * 3.07f) + 2.2f * sm(24.1f, 25, t) + 88.f * easeIn(24.53f, 25, t));
    planet.flame = mix(V{1.f, .32f, .055f}, V{1.f, .81f, .55f}, sm(22.8f, 24.57f, t));
    vignette = .52f;
    bloom = .13f;
    grain = .51f;
    halation = .065f;
    dispersion = .28f;
    exposure = 1.22f - .34f * sm(22.68f, 23.4f, t);
    contrast = 1.016f;
    cam.aim(Z * f, {}, 1);
}
