#pragma once
#include <cstdint>
#include <cstdlib>
#include <algorithm>
using std::min;
using std::max;
inline int constrain(int n,int lo,int hi){return min(hi,max(lo,n));}
extern "C" { extern uint32_t simTime; }
using byte=uint8_t;
class String{};
uint32_t esp_random();
inline uint32_t millis(){return simTime;}
inline bool psramFound(){return true;}
#define ps_calloc calloc

inline void delay(uint32_t ms) {simTime+=ms;}
