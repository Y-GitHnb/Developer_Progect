#include "Love/companion.h"
#include <cassert>
#include <cstdio>
extern "C" {uint32_t simTime=30000;}
uint32_t esp_random(){return 0x1234;}
static Packet sent{};
bool sendSignal(Signal kind,uint32_t id){sent.kind=kind;sent.id=id;return true;}
bool sendPet(const Pet::Record &r,uint32_t a){sent=Packet{PetSync,a,r};return true;}
int main(){
    using namespace Companion;
    using namespace Pet;
    Preferences prefs;
    begin(prefs,false);
    HomeScene::State state;
    auto select=[](int i){assert(click(true));turn(i,simTime);assert(click(true));};
    select(0);turn(1,simTime);assert(!click(true));
    fill(state,simTime);
    assert(state.hunger==84 && state.pose==Eating && state.food==1);
    select(1);turn(-1,simTime);simTime+=300;turn(1,simTime);
    assert(!click(true));
    auto remote=sent;
    remote.record.add(true,Rub);
    assert(receive(remote));assert(!receive(remote));fill(state,simTime);
    assert(state.pose==Together && state.love==71);
    select(2);turn(3,simTime);assert(click(true));
    simTime+=550;assert(!click(true));
    fill(state,simTime);assert(state.pose==Pounce);
    assert(!prefs.writes);
    simTime+=8100;update(simTime,true,prefs);assert(prefs.writes==1);
    simTime+=61000;update(simTime,true,prefs);assert(prefs.writes==1);
    select(3);assert(!click(false));fill(state,simTime);assert(state.trip==Home);
    select(3);turn(2,simTime);assert(!click(true));assert(sent.kind==PetVisit);
    assert(receive(Packet{PetAck,sent.id,{}}));fill(state,simTime);
    assert(state.pose==Depart);
    simTime+=4500;update(simTime,true,prefs);fill(state,simTime);assert(state.pose==Away);
    update(simTime,false,prefs);fill(state,simTime);assert(state.pose==Arrive && state.trip==Home);
    assert(receive(Packet{PetVisit,121,{}}));assert(sent.kind==PetAck);
    assert(!receive(Packet{PetVisit,121,{}}));assert(receive(Packet{PetReturn,121,{}}));
    begin(prefs,false); fill(state,simTime);assert(state.love==81);
    puts("Companion interaction, sync, visit and save passed");
}
