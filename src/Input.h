#pragma once
#include "World.h"
namespace input {
struct Hand { bool tracked{},grip{},trigger{},action{}; noise::Vec pos{},angle{}; world::Ptr held{},pulling{}; int slot=-1; };
bool install();
bool rtReady();
Hand read(int hand);
void consume(unsigned grips,unsigned triggers,unsigned actions=0);
bool editing();
void watchHolsters(bool active);
}
