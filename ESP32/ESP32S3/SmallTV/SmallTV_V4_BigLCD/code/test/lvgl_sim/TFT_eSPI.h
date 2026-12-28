#pragma once
#include <cstdint>
#include <cstring>
#include <cassert>
#include <cstdlib>
#include <vector>
struct TFT_eSPI {
 bool writing=false;
 // No DMA entry points: the V4 board requires synchronous SPI.
 unsigned strips=0;
 void startWrite(){assert(!writing);writing=true;}
 void endWrite(){assert(writing);writing=false;}
 uint16_t buf[240][320]={};
 void resetViewport(){}
 void setSwapBytes(bool){}
 void pushImage(int x,int y,int w,int h,uint16_t* data) {
   assert(writing && w*h<=320*24);
   ++strips;
   assert(x>=0 && y>=0 && w>0 && h>0 && x+w<=320 && y+h<=240);
   for(int i=0;i<h;i++) memcpy(&buf[y+i][x],data+i*w,2*w);
 }
};
struct TFT_eSprite: public TFT_eSPI{
 void* createSprite(int,int){return buf;}
 void* getPointer(){return buf;}
};
