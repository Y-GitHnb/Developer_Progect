#pragma once
#include "home.h"
#include "../Display/gait.h"

namespace HomeScene {
using namespace Pet;
// Each entry is an episode, with its own approach, gesture and rest phases.
// A shuffled start avoids running both TVs in lockstep.
inline Pose choose(const State &s, uint32_t n){
    unsigned k=n%10;
    if(Schedule::night(s.hour))return k<8?Sleep:Roll;
    if(s.thunder && k<6)return Thunder;
    if(s.hunger<32 && k<5)return Hungry;
    if((s.energy<22 || s.idleMs>=7200000) && k<6)return Sleep;
    if(s.mood<34 && k<5)return Sulk;
    if(s.idleMs>2700000 && k==6)return Ask;
    if(s.hour>=8 && s.energy>=40 && s.mood>=50 && k==9)return Run;
    if(s.status==2 && k==7)return Nuzzle;
    if(s.love>78 && k==8)return Roll;
    int t=s.indoor!=-127?s.indoor:s.weatherValid?s.temp:22;
    if(k<3){
        if(t>=29)return Hot;
        if(t<=15)return Cold;
        if(s.weatherKind==3)return Rain;
        if(s.weatherKind==4)return Snow;
        if(s.weatherKind==1 && s.hour>=8 && s.hour<17)return Sun;
    }
    if(s.hour<8 && k<7)return k&1?Wash:Stretch;
    if(s.hour>=11 && s.hour<13 && k<5)return k&1?Hungry:Snack;
    if(s.hour>=13 && s.hour<15 && k<7)return Sleep;
    if(s.hour>=15 && s.hour<18 && k<6)return k&1?Yarn:Butterfly;
    if(s.hour>=18 && s.hour<21 && k<5)return k&1?Ask:Nuzzle;
    if(s.hour>=21 && k<6)return k&1?Roll:Sleep;
    if(s.love<30 && k<5)return Window;
    constexpr Pose day[]={Tail,Walk,Wash,Stretch,Yarn,Butterfly,Window,Nuzzle,Box,Roll,Snack,Ask};
    return day[(n/10)%12];
}

struct Routine {
    uint32_t since=0, duration=0, seed=1;
    Pose pose=Idle;
    int x=167, origin=167, target=167;
    int wandX=160;
    uint32_t random(){
        seed=1664525u*seed+1013904223u;
        return seed>>4;
    }
    void start(Pose next,uint32_t now,const State &s){
        since=sampled=now;pose=next;origin=x;target=x;
        speed=0;leg=0;resting=false;
        duration=5300+random()%5200;
        switch(next){
        case Sleep: case Cold:
            target=245;duration=18000+random()%16000;break;
        case Run:duration=4450;target=x<160?268:52;break;
        case Butterfly:case Yarn:target=x<160?262:58;break;
        case Walk:target=x<150?240:70;break;
        case Hungry: case Snack: target=88;break;
        case Rain: case Snow: case Window: case Sun: target=161;break;
        case Eating:target=142;break;
        case Nuzzle: case Thunder: target=(s.sideB?s.b:s.a)==Schedule::Activity::Work?110:228;break;
        case Box:target=222;break;
        case Depart:target=282;break;
        case Arrive:origin=282;target=158;break;
        case Away:target=282; break;
        case Pounce:target=wandX;break;
        case Together: case Ask:case Enjoy:case Shy:case Refuse:target=160;break;
        default:target=limit(x,67,253);break;
        }
        x=origin;position=origin*1000;
        if(pursuit()){
            toy=limit(x+(target>x?36:-36),35,283);
            right=target>x;
            facing=right?256:-256;
        }
    }
    // Travel in 1/1000 px. Velocity is px/s. Integrate elapsed time even
    // when several encoder events are consumed during a single screen frame.
    int position=167000, speed=0, stride=0, toy=160, facing=-256;
    uint32_t sampled=0, stopped=0;
    unsigned leg=0;
    bool right=false, resting=false;
    bool pursuit() const {return pose==Run || pose==Butterfly || pose==Yarn;}
    bool travelling() const {return speed || x!=target;}
    bool preparing(uint32_t now) const {
        return pursuit() && !leg && now-since<160;
    }
    void move(uint32_t now,int maximum){
        uint32_t dt=now-sampled;
        sampled=now;
        if(dt>100)dt=100; // don't teleport after a blocked frame or page slide
        while(dt){
            const int ms=dt>8?8:int(dt);
            dt-=ms;
            const int gap=target*1000-position;
            const int distance=gap<0?-gap:gap;
            const int sign=gap>0?1:-1;
            const int v=speed<0?-speed:speed;
            // Rotate the shoulders through a front-facing pose over ~160 ms.
            // A fast reversal still finishes its braking step facing forward.
            if(distance>0 && v<65)right=gap>0;
            facing=limit(facing+(right?1:-1)*ms*3,-256,256);
            // Plant before setting off in the opposite direction. Let the
            // chest turn past centre before accelerating into the new step.
            if(distance && !v && sign*facing<0)continue;
            const int brake=1800;
            const bool reverse=(speed>0 && gap<0) || (speed<0 && gap>0);
            int accel=(reverse || v*v*1000>=2*brake*distance)?-brake:1050;
            int next=limit(v+accel*ms/1000,0,maximum);
            if(!gap){speed=0;break;}
            if(!reverse && !next)next=1;
            int step=(v+next)*ms/2;
            if(!reverse && step>=distance){step=distance;next=0;}
            const int heading=reverse?-sign:sign;
            int dest=limit(position+heading*step,36000,284000);
            if(dest==position && reverse)next=0;
            int travel=dest-position;
            stride=(stride+CatMotion::advance(travel<0?-travel:travel,(v+next)/2))%CatMotion::cycle;
            position=dest;
            speed=heading*next;
        }
        x=(position+500)/1000;
    }
    void advance(const State &s,uint32_t now){
        if(s.menu==Wand){
            target=wandX=s.touch.toy;
            move(now,190);
            return;
        }
        if(s.menu==Stroke){x=160;target=x;position=x*1000;speed=0;return;}
        if(!s.started && s.pose==Idle && s.menu==Browse && elapsed(now,since,duration)){
            Pose p=choose(s,random());
            if(p==pose && p!=Sleep)p=Walk;
            start(p,now,s);
        }
        if(pose==Pounce){
            int a=int((now-since)>510?510:now-since);
            x=origin+(target-origin)*a/510;
            position=x*1000;
            return;
        }
        if(preparing(now))return;
        if(pursuit() && sampled-since<160)sampled=since+160;
        const int maximum=pursuit()?182:pose==Eating || pose==Arrive || pose==Depart?166:98;
        move(now,maximum);
        if(!pursuit())return;
        if(!travelling() && !resting){resting=true;stopped=now;}
        if(resting && elapsed(now,stopped,pose==Run?205:350) && (pose!=Run || leg<2)){
            ++leg;
            resting=false;
            target=pose==Run && leg==2?167:(target<160?268:52);
        }
        // Toy leads the cat. It remains visible even when the cat catches up.
        if(pose!=Run){
            const int lead=limit(target-x,-32,32);
            const int sign=lead? (lead<0?-1:1) : (right?1:-1);
            const int goal=limit(x+lead+sign*7,35,283);
            toy+=limit(goal-toy,-11,11);
        }
    }
};
}
