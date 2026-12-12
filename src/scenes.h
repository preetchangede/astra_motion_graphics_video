#pragma once
#include "room.h"
#include "helium.h"
void Stage::energy(){helium::build(*this);}
void Stage::thermal(){}
void Stage::assembly(){}
void Stage::network(){}
void Stage::forest(){}
inline void sceneEffects(Plate&p,const Stage&s){if(s.t>=25 && s.t<32.5f)helium::emulsion(p,s);}
