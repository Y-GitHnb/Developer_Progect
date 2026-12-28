#pragma once
#include <stdint.h>
#include <string.h>

namespace Pet {
enum Menu : uint8_t { Browse, Actions, Food, Stroke, Wand, Letter };
enum Action : uint8_t { Meal, Fish, Can, Treat, Rub, Catch, ActionsCount };
enum Pose : uint8_t { Idle, Walk, Run, Wash, Stretch, Yarn, Window, Butterfly, Sleep, Nuzzle,
    Tail, Roll, Box, Snack, Sun, Rain, Snow, Thunder, Hot, Cold, Hungry, Sulk, Ask,
    Eating, Refuse, Enjoy, Shy, Chase, Pounce, Together, Depart, Arrive, Away };
enum Visit : uint8_t { Home, Calling, Outside, Hosting };
inline int limit(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
inline bool elapsed(uint32_t now,uint32_t since,uint32_t duration){return now-since>=duration;}

// Two independent sets of monotone counters. An older heartbeat or a replay
// cannot grant an action twice. A reconciles clamping/decay after both merge.
struct Record {
    uint16_t count[2][ActionsCount]{};
    uint8_t hunger=75,mood=80,love=50,version=1;
    bool valid() const {return version==1 && hunger<=100 && mood<=100 && love<=100;}
    void reward(unsigned a,int times=1){
        static const int8_t gains[][3]={{18,6,4},{9,13,5},{20,7,9},{7,16,6},{0,16,8},{-4,14,10}};
        if(a>=ActionsCount)return;
        hunger=limit(hunger+gains[a][0]*times,10,100);
        mood=limit(mood+gains[a][1]*times,10,100);
        love=limit(love+gains[a][2]*times,0,100);
    }
    void add(bool side,unsigned a){
        if(a>=ActionsCount)return;
        ++count[side][a]; reward(a);
    }
    bool merge(const Record &other,bool side){
        if(!other.valid())return false;
        const Record before=*this;
        bool same=true;
        for(int i=0;i<2;++i) for(int a=0;a<ActionsCount;++a){
            const int16_t diff=int16_t(other.count[i][a]-count[i][a]);
            if(diff>0){count[i][a]=other.count[i][a]; reward(a,diff);}
            if(diff<0)same=false;
        }
        if(side && same){hunger=other.hunger;mood=other.mood;love=other.love;}
        return memcmp(this,&before,sizeof(before))!=0;
    }
};
static_assert(sizeof(Record)==28,"pet save layout");

// Visit leases are local and ephemeral. A lost request or ack cannot strand the cat.
struct Trip {
    Visit state=Home;
    uint32_t id=0, since=0, previous=0, retry=0;
    void reset(){previous=id; id=0; state=Home;}
    void call(uint32_t token,uint32_t now){id=token;since=retry=now;state=Calling;}
    bool accept(uint32_t token,bool side,uint32_t now){
        if(!token || token==previous || state==Outside || (state==Calling && !side))return false;
        if(state==Hosting)return token==id;
        id=token;since=now;state=Hosting;return true;
    }
    bool ack(uint32_t token,uint32_t now){
        if(state!=Calling || token!=id || elapsed(now,since,6000))return false;
        state=Outside;since=now;return true;
    }
    bool expired(uint32_t now,bool online) const{
        return state!=Home && (!online || elapsed(now,since,state==Calling?6000:60000));
    }
};

struct Touch {
    uint32_t last=0;
    int toy=160, strokes=0, direction=0, pace=0;
    bool fast=false;
    void move(Menu menu,int step,uint32_t now){
        int dir=step>0?1:-1;
        int n=limit(step,-12,12); if(n<0)n=-n;
        uint32_t dt=now-last;
        if(menu==Wand)toy=limit(toy+limit(step,-21,21)*12,36,284);
        if(menu==Stroke){
            fast=n>=4 || (direction && dt<45);
            if(!fast)strokes=limit(strokes+n+(dir==-direction),0,20);
        }
        pace=direction && dt<100?2:1;
        direction=dir;last=now;
    }
};
}
