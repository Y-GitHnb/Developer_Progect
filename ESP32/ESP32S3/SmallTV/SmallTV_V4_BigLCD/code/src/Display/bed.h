#pragma once
#include <stdint.h>

#include <stddef.h>
namespace Bed {
constexpr int size=40;
constexpr int bytes=size*size*3;
struct Position {
    int x,y,dir;
    explicit Position(bool b):x(b?225:192),y(b?122:123),dir(b?-1:1){}
    int faceX() const {return x+(dir==1?22:17);}
    int faceY() const {return y+(dir==1?14:16);}
    int phoneX() const {return x+(dir==1?28:12);}
    int phoneY() const {return y+(dir==1?22:24);}
};
}

// RGB565 backgrounds and tightly packed RGB565A8 sprites in home_assets.bin.
namespace HomeAssets {
constexpr int deskSize=68, lightW=108, lightH=40, flowerSize=34;
constexpr size_t screenBytes=320*240*2, deskBytes=deskSize*deskSize*3, catBytes=58*58*3;
constexpr size_t deskOffset=3*screenBytes;
constexpr size_t bedOffset=deskOffset+2*deskBytes;
constexpr size_t catOffset=bedOffset+4*Bed::bytes;
constexpr size_t lightsOffset=catOffset+4*catBytes;
constexpr size_t flowerOffset=lightsOffset+lightW*lightH*3;
constexpr size_t total=flowerOffset+flowerSize*flowerSize*3;
}
