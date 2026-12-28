#include <cstdio>
#include <cassert>
#include <TFT_eSPI.h>
#include "Display/ui.h"
#include "Clock/face.h"
#include "Encoder/input.h"
#include "Encoder/myRotary.h"
#include <vector>
extern "C"{uint32_t simTime=10;}
TFT_eSPI tft;
TFT_eSprite canvas;
void fill(uint16_t color){
 for(auto &r:canvas.buf) for(auto &c:r) c=color;
 Ui::invalidate();
}
void tick(int count){for(int i=0;i<count;i++){simTime++;Ui::tick();assert(!tft.writing);}}
void check(int color){for(auto &r:tft.buf) for(auto &c:r)assert(c==color);}
// Boot with input disabled just like the knob task. Exercise the real menu
// loop, including the hand-off to the splash and network setup.
MyRotaryEncoder myRotaryClass;
bool MyRotaryEncoder::isPressed() const {return false;}
static bool listening;
static uint32_t start;
static std::vector<Input::Event> turns;
static int displayed, remaining;
void Face::menuPage(int item,int seconds){displayed=item;remaining=seconds;}
void Input::enable(bool active){listening=active;}
bool Input::take(Event &e){
 assert(listening && simTime-start<8000);
 if(turns.empty() || simTime-start<turns.front().at) return false;
 e=turns.front();
 e.at+=start; // Test inputs are relative to menu entry, real events use millis().
 turns.erase(turns.begin());
 return true;
}
static void bootMenu(){
 using namespace Desk;
 bool selected=false;
 start=simTime;
 turns={{Input::Turn,2,50},{Input::Turn,-1,100},{Input::Down,0,6500},{Input::Up,0,6600}};
 assert(selectMode(Bird,selected)==Pond);
 assert(selected && displayed==1 && remaining==0 && !listening && turns.empty());
 start=simTime;
 turns={{Input::Turn,-1,80},{Input::Down,0,310},{Input::Up,0,400}};
 assert(selectMode(Bird,selected)==NetworkSetup);
 assert(selected && displayed==5 && !listening && turns.empty());
 start=simTime;
 assert(selectMode(Space,selected)==Space);
 assert(!selected && !listening && displayed==3 && simTime-start==6000);
 puts("Boot menu input, reverse, confirm, provisioning and timeout passed");
}
int main(){
 assert(Ui::begin());
 fill(0x1234);tick(50);check(0x1234);
 assert(tft.strips==10 && !tft.writing);
 Ui::slide(1);fill(0x2345);tick(55);
 assert(tft.buf[0][0]==0x1234 && tft.buf[239][0]==0x2345);
 for(auto &r:tft.buf)for(auto c:r)assert(c==0x1234 || c==0x2345);
 Ui::slide(-1);fill(0x3456);tick(35);
 assert(tft.buf[0][0]==0x3456 && tft.buf[239][0]!=0x3456);
 tick(140);check(0x3456);
 Ui::press(true);tick(20);assert(tft.buf[235][160]!=0x3456);
 Ui::press(false);tick(90);check(0x3456);
 canvas.buf[35][112]=0xABCD;Ui::invalidate(112,35,1,1);tick(20);
 assert(tft.buf[35][112]==0xABCD);
 for(int i=0;i<100;i++){Ui::slide((i%2)?1:-1);fill(10+i);tick(40);}
 tick(300);check(109);
 Ui::slide(4);fill(0x0101);tick(20);check(0x0101);
 Ui::slide(1);fill(0x0202);tick(20);check(0x0202);
 Ui::slide(-1);fill(0x0303);tick(35);
 assert(tft.buf[0][0]==0x0303 && tft.buf[239][0]!=0x0303);
 tick(180);check(0x0303);
 // One detent every 80 ms: 14 ms drawing, then a busy 66 ms SPI frame.
 // The first flush must include the new page even when LVGL runs refresh
 // before animation timers. Do not keep replaying old pages during a burst.
 Ui::settle();tick(30);
 for(int n=1;n<=9;++n){
  Ui::slide(1);fill(1000+n);
  simTime+=14;Ui::tick();
  assert(tft.buf[239][0]==1000+n);
  if(n>1)check(1000+n);
  simTime+=66;
 }
 Ui::slide(-1);fill(2000);simTime+=14;Ui::tick();
 assert(tft.buf[0][0]==2000);
 tick(240);check(2000);
 // Queued turns sampled 80 ms apart, but consumed 145 ms apart.
 Ui::settle();tick(20);
 const uint32_t first=simTime;
 Ui::slide(1,first);fill(2001);tick(145);
 Ui::slide(1,first+80);fill(2002);tick(20);check(2002);
 Ui::slide(-1,simTime-150);fill(2003);tick(20);check(2003);
 // Exercise wraparound without resetting LVGL's own time base.
 Ui::settle();simTime=UINT32_MAX-40;Ui::tick();
 Ui::slide(1,simTime);fill(2004);tick(80);
 Ui::slide(1,simTime);fill(2005);tick(20);check(2005);
 bootMenu();
 puts("LVGL 8.4.0 simulated panel passed");
}
