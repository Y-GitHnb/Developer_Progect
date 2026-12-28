#include <cassert>
#include <cstring>
#include <initializer_list>
#include "../src/Love/home.h"

int main(){
    using namespace Schedule;
    assert(!female(false) && female(true));
    assert(strcmp(avatarKey(false),avatarKey(true))!=0);
    assert(decodeEnd(0)==0 && decodeEnd(255u<<8)==0);
    for(unsigned m=600;m<=1425;m+=15){
        assert(decodeEnd(encodeEnd(m)|0x0184007f)==m);
    }
    // TimeLib Sunday=1. Dec 28 2026 is a Monday.
    auto at=[](int h,int m){return activity(2,false,h,m,1050);};
    assert(at(6,59)==Activity::Sleep);
    assert(at(7,0)==Activity::Phone);
    assert(at(8,29)==Activity::Phone);
    assert(at(8,30)==Activity::Work);
    assert(at(17,29)==Activity::Work);
    assert(at(17,30)==Activity::Phone);
    assert(at(21,59)==Activity::Phone);
    assert(at(22,0)==Activity::Sleep);
    assert(at(0,0)==Activity::Sleep);
    assert(activity(4,false,22,0,1425)==Activity::Sleep);
    assert(activity(1,false,10,10,1050)==Activity::Phone);
    assert(activity(7,false,14,10,1050)==Activity::Phone);
    assert(activity(0,false,14,10,1050)==Activity::Phone);
    assert(holiday(2027,1,1) && !holiday(2026,12,28));
    assert(activity(6,holiday(2027,1,1),14,10,1050)==Activity::Phone);
    HomeScene::State room;
    room.hour=17;
    for(bool b:{false,true}){
        room.setPeople(b,2,false,40,b?1080:1050,b?1050:1080);
        assert(room.a==Activity::Phone && room.b==Activity::Work);
        room.setPeople(b,2,false,40,1050,0);
        assert(room.a==Activity::Phone && room.b==Activity::Phone);
    }
}

