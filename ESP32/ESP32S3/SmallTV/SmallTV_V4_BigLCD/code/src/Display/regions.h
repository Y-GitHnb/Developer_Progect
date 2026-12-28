#pragma once
#include "ui.h"

// Half-open, clipped rectangles. Keep space for LVGL's own invalidations.
// Prefer combining nearby marks over pushing a whole frame when the list fills.
namespace Ui {
struct Rect {
    int16_t x, y, r, b;
    int area() const { return (r-x)*(b-y); }
    Rect join(Rect a) const {
        return {x<a.x?x:a.x,y<a.y?y:a.y,r>a.r?r:a.r,b>a.b?b:a.b};
    }
};
template<int N=16> struct Regions {
    Rect list[N];
    int count=0;
    void add(int x,int y,int w,int h) {
        int r=x+w, b=y+h;
        if(x<0)x=0;
        if(y<0)y=0;
        if(r>320)r=320;
        if(b>240)b=240;
        if(x>=r || y>=b)return;
        Rect a{int16_t(x),int16_t(y),int16_t(r),int16_t(b)};
        int best=0, cost=100000;
        for(int i=0;i<count;++i){
            int extra=a.join(list[i]).area()-a.area()-list[i].area();
            if(extra<cost){best=i;cost=extra;}
        }
        if(count<N && cost>72)list[count++]=a;
        else list[best]=a.join(list[best]);
    }
    void submit(){
        for(int i=0;i<count;++i){
            const Rect &a=list[i];
            invalidate(a.x,a.y,a.r-a.x,a.b-a.y);
        }
        count=0;
    }
};
}
