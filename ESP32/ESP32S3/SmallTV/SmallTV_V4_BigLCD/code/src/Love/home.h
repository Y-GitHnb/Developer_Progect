#pragma once
#include "pet.h"
#include "schedule.h"

namespace HomeScene {
struct State {
    int status=0,choice=0;
    bool sideB=false;
    Schedule::Activity a=Schedule::Activity::Work,b=Schedule::Activity::Work;
    void setPeople(bool localB,int dayOfWeek,bool holiday,int minute,int end,int peerEnd){
        sideB=localB;
        if(!peerEnd)peerEnd=end;
        a=Schedule::activity(dayOfWeek,holiday,hour,minute,sideB?peerEnd:end);
        b=Schedule::activity(dayOfWeek,holiday,hour,minute,sideB?end:peerEnd);
    }
    uint8_t hour=14,weatherKind=0,peerWeather=0;
    int8_t temp=0,peerTemp=0,indoor=-127;
    bool weatherValid=false, thunder=false;
    uint32_t daysTogether=0,lampRgb=0xffc864;
    int pageIndex=3,pageCount=9;
    uint8_t hunger=75,mood=80,love=50,energy=80;
    Pet::Menu menu=Pet::Browse;
    Pet::Touch touch;
    Pet::Visit trip=Pet::Home;
    Pet::Pose pose=Pet::Idle;
    uint32_t started=0,idleMs=0;
    uint8_t food=0;
    const char *bubble="";
};
void draw(const State &s);
void animate(uint32_t ms);
void leave();
}

