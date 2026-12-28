#include "../src/Love/routine.h"
#include <cassert>
#include <climits>
#include <cstdlib>
#include <initializer_list>
int main(){
    using namespace Pet;
    Record a,b;
    a.hunger=b.hunger=40;a.mood=b.mood=40;
    a.add(false,Meal);b.add(true,Rub);
    auto pending=a;
    assert(a.merge(b,false));
    assert(b.merge(pending,true));
    b.merge(a,true);
    assert(a.hunger==58 && a.mood==62 && a.love==62);
    assert(!memcmp(&a,&b,sizeof(a)));
    assert(!a.merge(pending,false) && !b.merge(a,true));
    Record bad=a;bad.love=150;
    assert(!b.merge(bad,true));
    a.count[0][Can]=b.count[0][Can]=65535;
    a.add(false,Can);assert(b.merge(a,true) && !b.count[0][Can]);
    Trip out,in;
    uint32_t t=UINT32_MAX-500;
    out.call(44,t);in.call(52,t);
    assert(!out.accept(52,false,t));
    assert(in.accept(44,true,t) && in.accept(44,true,t+1));
    assert(!out.ack(23,t+30));
    assert(out.ack(44,t+900));
    assert(!out.expired(t+1000,true) && out.expired(t+1000,false));
    assert(in.expired(t+61000,true));
    in.reset();assert(!in.accept(44,true,t+62000));
    out.call(62,t);assert(!out.ack(62,t+7000) && out.expired(t+7000,true));
    Touch touch;
    touch.move(Stroke,1,t);touch.move(Stroke,-1,t+150);assert(touch.strokes==3);
    touch.move(Stroke,1,t+180);assert(touch.fast);
    touch.move(Wand,INT_MAX,t+800);assert(touch.toy==284);
    touch.move(Wand,INT_MIN,t+900);assert(touch.toy==36);
    HomeScene::State s;
    s.hour=23;assert(HomeScene::choose(s,4)==Sleep);
    s.hour=7;assert(HomeScene::choose(s,5)==Wash);
    s.thunder=true;assert(HomeScene::choose(s,2)==Thunder);
    s.thunder=false;s.indoor=31;assert(HomeScene::choose(s,2)==Hot);
    s.indoor=12;assert(HomeScene::choose(s,2)==Cold);
    s.indoor=21;s.weatherKind=4;assert(HomeScene::choose(s,2)==Snow);
    // Reach and ground contact at the walk, in transition and at a trot.
    for(int speed : {98,120,150,182}){
        const int pace=CatMotion::paceFor(speed);
        assert(CatMotion::advance(CatMotion::length(pace)/2,speed)==CatMotion::cycle/2);
        for(int phase=0;phase<CatMotion::cycle;phase+=125){
            for(bool front:{false,true}){
                auto paw=CatMotion::step(phase,pace,front,true);
                auto other=CatMotion::step((phase+CatMotion::cycle/2)%CatMotion::cycle,pace,front,false);
                assert(paw.x==other.x && paw.lift==other.lift);
                assert(paw.x>=-11 && paw.x<=11 && paw.lift>=0 && paw.lift<=6);
                if(speed==98)assert(front ? paw.x<=7 : paw.x>=-7);
            }
        }
        // A forepaw remains on the same floor pixel during stance, within rounding.
        int startX=CatMotion::step(0,pace,true,true).x;
        for(int mm=0;mm<=14000;mm+=1000){
            auto paw=CatMotion::step(CatMotion::advance(mm,speed),pace,true,true);
            assert(!paw.lift && abs(startX-paw.x-mm/1000)<=1);
        }
    }
    // Run a lap in the room. Stride follows displacement, not the number of UI polls.
    s.hour=15; s.weatherKind=1;
    HomeScene::Routine cat;
    cat.start(Run,t,s);
    const int start=cat.x;
    cat.advance(s,t+40);
    assert(cat.x==start);
    int previous=cat.x, fastest=0, left=0, right=0;
    for(unsigned dt=80;dt<=3900;dt+=40){
        cat.advance(s,t+dt);
        const int d=cat.x-previous;
        if(d>0)right+=d;
        else left-=d;
        if(d>fastest)fastest=d;
        assert(d<=10 && d>=-10 && cat.x>=36 && cat.x<=284);
        previous=cat.x;
    }
    assert(left>180 && right>180 && fastest>=7);
    s.menu=Wand;
    s.touch.toy=45;
    cat.start(Idle,100,s);
    cat.advance(s,300);
    previous=cat.x;
    for(int i=0;i<20;++i)cat.advance(s,300);
    assert(cat.x==previous);
    s.touch.toy=270;
    cat.advance(s,340);
    assert(cat.x<=previous+5);
    for(int i=380;i<2500;i+=40)cat.advance(s,i);
    assert(cat.x==270 && cat.right);
    s.hunger=12;assert(HomeScene::choose(s,1)==Hungry);
}
