#pragma once
#include <lvgl.h>
#include <stdint.h>
#include <cstring>

#include "gait.h"

// Side view, +x forward, +y up. The far paws land one row higher.
namespace CatMotion {
struct Brush {
    lv_color_t *canvas;
    int cx,floor,dir;
    void put(int x,int y,lv_color_t c,int a=255){
        int px=cx+dir*x,py=floor-y;
        if(unsigned(px)>=320 || unsigned(py)>=240)return;
        auto &dst=canvas[py*320+px];
        dst=a==255?c:lv_color_mix(c,dst,a);
    }
    void dab(int x,int y,int r,uint32_t color){
        lv_color_t c=lv_color_hex(color);
        for(int j=-r;j<=r;++j)for(int i=-r;i<=r;++i){
            const int d=i*i+j*j-r*r;
            if(d<=r)put(x+i,y+j,c,d<0?255:d==0?180:80);
        }
    }
    void bone(int x,int y,int u,int v,int r,uint32_t color){
        int dx=u-x,dy=v-y;
        int n=dx<0?-dx:dx;
        if(dy>n)n=dy;
        if(-dy>n)n=-dy;
        if(!n){dab(x,y,r,color);return;}
        for(int i=0;i<=n;i+=r>2?2:1)dab(x+dx*i/n,y+dy*i/n,r,color);
    }
    void leg(int anchor,int height,int x,int lift,bool front,bool nearSide){
        const int sole=lift+(nearSide?1:2);
        const int reach=x-anchor;
        const uint32_t fur=nearSide?0xafa395:0x746b60;
        const uint32_t sock=nearSide?0xf4e9d8:0xbfb3a3;
        const int wrist=x-(front?1:2),ankle=sole+(front?3:4);
        if(front){
            // The elbow folds back while the carpus moves forwards.
            int elbow=anchor+reach/3-2;
            int h=(height+ankle)/2;
            bone(anchor,height-2,elbow,h,2,fur);
            bone(elbow,h,wrist,ankle,2,fur);
        }else{
            // A feline hind leg has a forward stifle and a rear-facing hock.
            int knee=anchor+3+reach/3;
            int hock=anchor-3+reach*2/3;
            dab(anchor,height-2,4,fur);
            bone(anchor,height-2,knee,height-5,3,fur);
            bone(knee,height-5,hock,ankle+2,2,fur);
            bone(hock,ankle+2,wrist,ankle,1,fur);
            if(nearSide)bone(anchor-2,height-3,anchor+1,height-4,1,0x897e72);
        }
        bone(wrist,ankle,x,sole,1,sock);
        dab(x+1,sole,1,sock);
        if(nearSide)put(x,sole-1,lv_color_hex(0xcba385),135);
    }
    void face(const uint8_t *src,int x,int y){
        // Use the existing kitten's face and ears, including translucent fur.
        if(!src)return;
        for(int row=23;row<=43;++row){
            int end=row<30?36:row<39?38:37-(row-39);
            int start=row<41?17:21+(row-41)*2;
            for(int col=start;col<=end;++col){
                auto *p=src+3*(58*row+col);
                if(!p[2])continue;
                lv_color_t c;memcpy(&c,p,2);
                put(x+27-col,y+33-row,c,p[2]);
            }
        }
    }
    void draw(const uint8_t *src,int phase,int velocity,int crouch,int wag,int side){
        int speed=velocity<0?-velocity:velocity;
        const int pace=paceFor(speed);
        const int moving=speed>=72?256:speed*256/72;
        // Each diagonal pair supports the body in turn. Compress at
        // mid-stance and rise gently during the transfer of weight.
        const int t=(phase+cycle/2-10000)%(cycle/2);
        const int u=(t>12000?24000-t:t)*256/12000;
        const int bob=blend(0,(u*3+128)/256-1,moving);
        const int span=blend(4,10,side);
        const int hip=18+bob-crouch;
        const int chest=18+bob-crouch-pace/256;
        int lift=blend(19+wag,7+wag,pace);
        int reach=blend(0,blend(12,20,pace),side);
        int tx=-span,ty=hip;
        for(int i=1;i<=12;++i){
            int x=-span-reach*i/12+(i>9?(i-9)*(i-9)*(256-pace)/460:0);
            int y=hip+lift*i/12+(i*(12-i)*(wag+4))/42;
            bone(tx,ty,x,y,2,i==12?0xf2e6d3:(i/2)%2?0x766656:0xbca88f);
            tx=x;ty=y;
        }
        auto feet=[&](bool front,bool nearSide){
            const Paw paw=step(phase,pace,front,nearSide);
            int base=front?span:-span;
            const int rest=nearSide?-2:2;
            const int dx=blend(rest,paw.x,moving*side/256);
            leg(base,front?chest:hip,base+dx,blend(0,paw.lift,moving),front,nearSide);
        };
        feet(false,false); feet(true,false);
        // Flexible spine. Use the coat texture on the supplied atlas for
        // the flanks and lighten the underside along the belly.

        for(int i=-span-6;i<=span+6;++i){
            int d=i<0?-i:i;
            int end=d>span?d-span:0;
            int mid=(hip*(span-i)+chest*(span+i))/(2*span);
            if(d<span*2/3)++mid;
            int radius=8-(end*end+3)/7;
            for(int j=-radius;j<=radius;++j){
                lv_color_t c=lv_color_hex(0xbca68c);
                if(src){
                    int sx=46-i*7/(span+6);
                    int sy=33-j;
                    auto *p=src+3*(58*sy+sx);
                    if(p[2]>128)memcpy(&c,p,2);
                }
                if(j<=-3)c=lv_color_mix(lv_color_hex(0xfff4df),c,184);
                if(j==radius)c=lv_color_mix(lv_color_hex(0x756450),c,112);
                put(i,mid+j,c);
            }
        }
        feet(false,true); feet(true,true);
        dab(span+2,chest+1,6,0xeee2cc);
        face(src,blend(0,span+5,side),chest+5-(bob>0?1:0));
    }
};
}
