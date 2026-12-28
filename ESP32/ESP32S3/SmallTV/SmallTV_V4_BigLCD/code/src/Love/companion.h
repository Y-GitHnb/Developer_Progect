#pragma once
#include "home.h"
#include "loveLink.h"
#include <Preferences.h>

namespace Companion {
void begin(Preferences &store,bool sideB);
void switchSide(bool sideB);
void resetMenu();
void turn(int delta,uint32_t at);
bool click(bool online);
bool update(uint32_t now,bool online,Preferences &store);
bool receive(const Packet &p);
void sync();
void fill(HomeScene::State &s,uint32_t now);
bool pinkLight();
bool takeChime();
}

