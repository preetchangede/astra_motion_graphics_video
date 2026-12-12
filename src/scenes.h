#pragma once
#include "room.h"
#include "helium.h"
#include "eclipse.h"
void Stage::energy() {
    if (t < 772.f / 24)
        helium::build(*this);
    else if (t < 44)
        wing::foil(*this);
    else
        engraved::setup(*this);
}
#include "rotor.h"
void Stage::thermal() {
    if (t < 60)
        furnace::trace(*this);
    else if (t < 70)
        rotor::build(*this);
    else if (t < 75)
        coolant::build(*this);
    else
        radiant::build(*this);
}
#include "bus.h"
#include "upset.h"
void Stage::assembly() {
    if (t < 98.625f)
        bus::surface(*this);
    else
        upset::stage(*this);
}
#include "relay.h"
#include "eye.h"
void Stage::network() {
    if (t < 114.5f)
        firefly::hero(*this);
    else if (t < 119)
        relay::map(*this);
    else
        surveyor::set(*this);
}
#include "basin.h"
#include "anomaly.h"
#include "dispatch.h"
void Stage::forest() {
    valley::camera(*this);
}
inline void sceneEffects(Plate& p, const Stage& s) {
    if (s.t >= 25 && s.t < 772.f / 24)
        helium::emulsion(p, s);
    else if (s.t >= 40.5f && s.t < 52)
        engraved::annotate(p, s);
    else if (s.t >= 52 && s.t < 60)
        furnace::display(p, s);
    if (s.t > 57.45f && s.t < 70) rotor::whirl(p, s);
    if (s.t >= 70 && s.t < 89) radiant::paint(p, s);
    if (s.t >= 89 && s.t < 98.625f) bus::curtain(p, s);
    if (s.t >= 98.625f && s.t < 104) upset::draw(p, s);
    if (s.t >= 104 && s.t < 114.5f) firefly::gleam(p, s);
    if (s.t >= 114.5f && s.t < 119) relay::paths(p, s);
    if (s.t >= 119 && s.t < 124) surveyor::transmission(p, s);
    if (s.t >= 124 && s.t < 148.29f) {
        if (s.t >= valley::hold) {
            valley::dispatch(p, s);
            return;
        }
        valley::plate(p, s);
        if (s.t >= 134.f) valley::anomaly(p, s);
        if (s.t >= 143.539f) valley::dispatch(p, s);
        if (s.t < 129.13f) valley::imprint(p, s);
        if (s.t < 126.851f) surveyor::transmission(p, s);
    }
}
