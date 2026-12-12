#pragma once
#include "stage.h"
// Geometric softboxes in a virtual black studio. A change of position
// changes the reflected strip, even on two parallel metal faces.
inline float rectLight(float x, float y, float a, float b, float soft) {
    return sm(a + soft, a - soft, abs(x)) * sm(b + soft, b - soft, abs(y));
}
V Stage::environment(V p, V dir, float rough) const {
    V d = light.turn * dir;
    V q = light.turn * p;
    q *= param[31] > 0 ? param[31] : 1;
    float sc = .014f + rough * rough * .93f;
    V c = light.ambient;
    float x = d.x + .094f * q.x, z = d.z + .094f * q.z, y = d.y + .094f * q.y;
    // broad silk overhead with a silver edge
    float off = x - .21f * z + .47f + .12f * light.travel;
    float diffuse = sm(-.05f, .89f, d.y) * (.34f + .63f * sm(.69f, -.3f, off));
    c += light.sky * diffuse;
    if (d.y > .01f) {
        float a = rectLight(off, z - .16f, .34f, .74f, sc + .029f);
        float b = rectLight(off - .39f, z - .155f, .016f, .728f, sc);
        c += light.key * ((a * (1.32f + .85f * sm(-.44f, .23f, off)) + b * 4) * sm(.01f, .37f, d.y));
        c += light.rim * (gl((z + .73f + x * .09f) / (.071f + sc)) * sm(.03f, .35f, d.y) * 2.92f);
    }
    // the narrow seam sweeps the side and front walls
    float blade = x - .29f * y - light.blade;
    c += light.fill * (rectLight(blade, y - .15f, .061f, .91f, sc) * 4.2f * sm(.08f, .32f, d.z));
    c += light.key * (gl((blade + .074f) / (.018f + sc * .58f)) * sm(.1f, .65f, d.z) * 2.8f);
    if (d.x > .01f) {
        float a = rectLight(z - .18f * y - .11f - light.travel * .14f, y - .23f, .13f, .66f, .04f + sc);
        c += light.fill * (a * 2.6f * sm(.04f, .52f, d.x));
    }
    if (d.x < -.01f) {
        c += light.rim *
             (rectLight(z + .32f + y * .2f, y - .13f, .097f, .79f, sc) * 3.2f * sm(-.01f, -.38f, d.x));
        c += light.key * (gl((z - .27f) / (.055f + sc)) * .64f * sm(-.01f, -.58f, d.x));
    }
    if (d.y < 0) c += light.low * (sq(d.y) * (.12f + 1.1f * gl((z + .12f) / (.24f + sc))));
    c += light.fill * (.054f * g((d.y - .25f) / .47f));
    if (space > 0.f) {
        float rough2 = sq(rough);
        float l = sat(dot(dir, solar)), e = dot(dir, earthward);
        float br = gl((1 - l) / (.004f + rough2 * .21f));
        float edge = sm(.24f - rough, .33f + rough, e);
        V reflection = V{.24f, .52f, 1.f} * (edge * .31f) + one * .004f;
        reflection += frost * (.38f * gl((e - .3f) / (.05f + rough)) + .24f * pow5(sat(e)));
        reflection += warm * (br * power * (.42f + 1 / (rough2 + .019f)) + .032f * power * pow4(l));
        c = mix(c, reflection + c * .21f, space);
    }
    return c * light.intensity;
}
V Stage::sky(V d) const {
    float u = dot(cam.right, d) * cam.focal, v = dot(cam.up, d) * cam.focal;
    V c = light.ambient * (.18f + .48f * g(1.4f * u) * g(2.1f * v));
    c += light.sky * (.045f * gl(1.6f * u + .63f) * gl(v * 1.5f - .51f));
    if (planet.active) {
        float occ;
        V ray = planet.view * V{dot(cam.right, d), dot(cam.up, d), -dot(cam.front, d)};
        if (param[8] != 0) ray = norm(ray - X * (-ray.z * param[8] / planet.focal));
        c = planet.emit(ray, occ) * planet.light;
    } else if (space > 0)
        c = mix(c, V{.00023f, .00037f, .00075f}, space);
    return c;
}
V Stage::trace(V o, V d, float& depth, int bounce) const {
    Contact c;
    if (!scene || !contact(scene, o, d, c)) {
        depth = inf;
        return bounce ? environment(o, d, .12f) : sky(d);
    }
    depth = c.distance;
    auto idx = faces[c.index];
    Mat m = mats[c.index];
    if (m.kind == Glow) return m.albedo;
    const Vertex &a = vertices[idx.a], &b = vertices[idx.b], &e = vertices[idx.c];
    float w = 1 - c.u - c.v;
    V p = o + d * depth, uv = a.uv * w + b.uv * c.u + e.uv * c.v;
    V n = a.n * w + b.n * c.u + e.n * c.v;
    if (n.len2() < .01f) n = c.normal;
    n = norm(n);
    if (dot(n, d) > 0) n = -n;
    if (m.kind == Window && !bounce) {
        // The grazing aisle floor is a real secondary view. Its reflections
        // are allowed to reach much further than those on a chip bevel.
        float scratch = noise(p.x * 2.66f, p.z * 186.7f);
        float patina = noise(p.x * 6, p.z * .29f);
        V normal = norm(n + V{scratch * .0027f, 0, patina * .0041f});
        V rr = reflect(d, normal);
        float probe;
        V c = trace(p + n * .001f, rr, probe, 1);
        float theta = pow4(sat(1 + dot(n, d)));
        float mixdown = .24f + .055f * scratch + .17f * theta;
        float grad = .58f + .42f * sm(1.f, 13.f, abs(p.z - 20));
        float end = sat(probe * .0065f);
        if (probe > 1e9f) c = {.006f, .022f, .036f};
        return c * ((1 - .57f * end) * mixdown * grad) + frost * (.0038f + .001f * scratch);
    }
    V emit, shaded = n;
    material(m, p, uv, n, d, emit, shaded);
    V r = reflect(d, shaded);
    float grazing = pow5(sat(1 + dot(d, shaded)));
    float rough = m.rough;
    V brdf = environment(p, r, rough);
    V keyDir = light.turn.inv() * V{-.4264f, .8528f, .3015f};
    if (space > 0) keyDir = solar;
    float lambert = sat(.91f * dot(shaded, keyDir) + .09f);
    float horizon = sat(.5f + .5f * shaded.y);
    float visibility = 1;
    if (!bounce && lambert > .035f && light.shadow > 0 &&
        blocked(scene, p + n * .00012f, keyDir, space > 0 ? 300.f : 16.f))
        visibility = 1 - light.shadow;
    V bounceColor;
    if (!bounce && light.bounce > .001f && rough < .46f && dot(r, n) > 0) {
        // One actual reflection ray, then evaluate the studio on distant hits.
        float travel;
        V other = trace(p + n * .0001f, r, travel, 1);
        if (travel < inf) {
            float alpha = light.bounce * sm(.50f, .13f, rough) * g(travel * .50f * rough);
            brdf = mix(brdf, other, alpha);
            bounceColor = other * (.032f * light.bounce);
        }
    }
    float flat = sm(.11f, .68f, rough);
    V diffuse = light.key * (lambert * visibility * .62f) + light.fill * (horizon * .18f) + V(light.dark);
    if (space > 0) {
        float lam = sat(dot(shaded, solar));
        V sunlight = V{1.f, .906f, .805f} * (lam * visibility * power * 1.26f);
        V blue = V{.061f, .132f, .273f} * (.13f + .88f * sat(.65f * dot(shaded, earthward) + .35f));
        diffuse = mix(diffuse, blue + sunlight + V(.017f), space);
        if (visibility < 1) brdf *= .46f + .54f * visibility;
    }
    brdf = brdf * (1 - .51f * flat);
    V color;
    if (m.kind == Die) {
        V key = brdf * (.022f + .44f * grazing);
        color = m.albedo * (diffuse * .37f + V(.023f)) + key * (1.f / (1.f + .41f * key.lum()));
    } else if (m.kind == Porcelain || m.kind == Carbon) {
        color = m.albedo * diffuse + brdf * (.023f + .46f * grazing);
    } else if (m.kind == Black || m.kind == Board || m.kind == Die || m.kind == Cap || m.kind == Panel) {
        color = m.albedo * (diffuse * .55f + brdf * .57f) + brdf * (.069f + .61f * grazing);
    } else {
        color = brdf * mix(m.albedo, one, grazing * .81f) + diffuse * m.albedo * (.094f + .36f * flat);
    }
    color = color * (.61f + .39f * visibility) + bounceColor + emit;
    if (!bounce && light.haze > 0) {
        float a = light.haze * depth;
        color = mix(color, light.fogColor, 1 - g(a));
    }
    return positive(color);
}
