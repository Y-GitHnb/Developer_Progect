#pragma once

namespace CatMotion {
// One cycle is a 32 px walk or a 48 px trot. Position stays in milli-pixels.
constexpr int cycle=48000;
inline int blend(int a,int b,int u){return (a*(256-u)+b*u+128)>>8;}
struct Paw { int x,lift; };
inline int paceFor(int speed){
    return speed<=100?0:speed>=180?256:(speed-100)*256/80;
}
inline int length(int pace){return blend(32000,cycle,pace);}
inline int advance(int distance,int speed){
    return distance*cycle/length(paceFor(speed));
}
inline int offset(int raw,int pace){
    const int v=raw*length(pace)/cycle;
    return v<0?-((-v+500)/1000):(v+500)/1000;
}

// At a walk each hind paw leads its diagonal partner. The offset closes
// to a two-beat trot as the cat picks up speed. A planted paw travels
// backwards by the distance the body advances, then folds under the chest.
inline Paw step(int phase,int pace,bool front,bool nearSide){
    const int lead=front?0:blend(8500,1300,pace);
    int t=(phase+lead+(front==nearSide?0:cycle/2))%cycle;
    const int contact=blend(24600,16000,pace);
    const int start=contact/2+(front?-2000:2000);
    if(t<=contact)return {offset(start-t,pace),0};
    // Ease through the swing with the wrist lifted early and lowered late.
    const int u=(t-contact)*256/(cycle-contact);
    const int hump=u*(256-u)/64;
    const int travel=u*u*(768-2*u)/65536;
    const int x=start-contact+contact*travel/256;
    return {offset(x,pace),blend(0,blend(4,front?6:5,pace),hump)};
}
}

