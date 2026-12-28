#include <cstdio>
#include <cassert>
#include <fstream>
#include <TFT_eSPI.h>
#include <lvgl.h>
#include "Display/paint.h"
#include "Display/ui.h"
#include "Love/home.h"

extern "C" {uint32_t simTime=20000;}
TFT_eSPI tft;
TFT_eSprite canvas;
uint32_t esp_random(){return rand();}
// Deliberately include internal game state for deterministic collision fixtures.
#include "Love/arcade.cpp"

static std::vector<uint8_t> asset(const char *name){
    std::ifstream f(std::string("src/Display/assets/")+name+".bin",std::ios::binary);
    assert(f);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
}
static unsigned pump(int pose,int frame){
    for(int i=0;i<20;++i){++simTime;Ui::tick();}
    for(int y=0;y<240;++y)for(int x=0;x<320;++x){
        if(tft.buf[y][x]!=canvas.buf[y][x]){
            printf("Missed pixel %d,%d pose=%d frame=%d\n",x,y,pose,frame);
            fflush(stdout);abort();
        }
    }
    return Ui::takeStats().pixels;
}
int main(int argc,char** argv){
    auto f=asset("uiFonts"),s=asset("symbols"),h=asset("home_assets");
    assert(Ui::begin());
    Paint::begin(canvas.getPointer(),{f.data(),nullptr,s.data(),nullptr,nullptr,nullptr,nullptr,h.data()});
    HomeScene::State room;room.daysTogether=500;room.status=2;
    room.weatherValid=true;room.temp=24;room.weatherKind=1;
    const bool chase=argc>1 && !strcmp(argv[1],"--chase");
    const bool walk=argc>1 && !strcmp(argv[1],"--walk");
    if(walk){room.pose=Pet::Walk;room.started=simTime;}
    if(chase){
        room.menu=Pet::Wand;room.hour=18;room.touch.last=simTime;
    }
    room.setPeople(false,2,false,0,1050,1050);
    HomeScene::draw(room); assert(pump(0,0)==76800);
    if(chase || walk || (argc>1 && !strcmp(argv[1],"--run"))){
        std::ofstream film(walk?".pio/kitten-walk.raw":chase?".pio/kitten-chase.raw":".pio/kitten-run.raw",std::ios::binary);
        assert(film);
        unsigned transferred=0, peak=0;
        const int count=walk?108:chase?155:110;
        for(int n=0;n<count;n++){
            film.write((char*)tft.buf,sizeof(tft.buf));
            simTime+=20;
            if(walk && (n==33 || n==86)){
                room.started=simTime;
                HomeScene::draw(room);
            }
            if(chase && n%3==0){
                const int delta=n>=6 && n<21?2:n>=30 && n<60?-2:n>=63 && n<93?2:n>=102 && n<117?-2:0;
                if(delta){
                    room.touch.move(Pet::Wand,delta,simTime);
                    HomeScene::draw(room);
                }
            }
            HomeScene::animate(simTime);
            unsigned area=pump(Pet::Run,n);
            if(area>=20000){printf("frame %d pixels %u\n",n,area);fflush(stdout);}
            transferred+=area;
            peak=max(area,peak);
        }
        printf("%d frames: peak=%u mean=%u pixels\n",count,peak,transferred/count);
        assert(peak<20000 && transferred>0);
        return 0;
    }
    HomeScene::animate(simTime);assert(pump(0,1)==0);
    unsigned peak=0;
    for(int n=0;n<30;n++){
        simTime+=145;HomeScene::animate(simTime);
        peak=max(peak,pump(0,n));
    }
    assert(peak<25000);
    printf("Daytime room peak %u\n",peak);
    for(int i=0;i<=Pet::Away+5;++i){
        room.pose=i>Pet::Away?Pet::Idle:Pet::Pose(i);
        room.menu=i>Pet::Away?Pet::Menu(i-Pet::Away):Pet::Browse;
        room.started=i==0?0:simTime;
        room.weatherKind=1+i%4; room.hour=i%3==0?22:14;
        room.setPeople(i%2,2,false,0,1050,1050);
        room.bubble="叮当来做客啦";
        if(i==Pet::Away)room.trip=Pet::Outside;else room.trip=Pet::Home;
        HomeScene::draw(room);pump(i,-1);
        for(int n=0;n<57;n++){
            simTime+=120;
            if(room.menu!=Pet::Browse && n%4==0){
                room.touch.move(room.menu,(n%24<12)?3:-3,simTime);
                room.choice=(n/4)%4;
                HomeScene::draw(room);
            }
            HomeScene::animate(simTime);
            pump(i,n);
            if(argc>1 && n==13)std::ofstream(".pio/pose"+std::to_string(i)+".raw",
                std::ios::binary).write((char*)tft.buf,sizeof(tft.buf));
        }
    }
    HomeScene::leave();
    using namespace Arcade;
    start(Dodge,0);pump(-1,0);
    for(int i=0;i<2;i++)Ddg::spawnEnemyBullet(160+2*i,204,2);
    tick(simTime);pump(-1,1);assert(lives==2);
    click();pump(-1,2);auto frozen=gameTime;
    simTime+=7000;tick(simTime);click();pump(-1,3);
    assert(gameTime==frozen && gameTime<Ddg::invulnUntil);
    start(Dodge,0);pump(-2,0);
    for(int i=0;i<7;i++){
        auto &e=Ddg::enemies[i];e.active=true;e.fighter=true;e.x=e.ox=22+i*43;
        e.y=e.oy=68;e.vx=0;e.vy=2;e.r=12;e.hp=1;
    }
    for(int i=0;i<12;i++)Ddg::spawnPlayerBullet(24+i*23,165);
    for(int i=0;i<6;i++)Ddg::spawnEnemyBullet(33+i*43,110,2);
    tick(simTime);unsigned busy=pump(-2,1);
    assert(busy<48000);printf("Dense battle %u\n",busy);
    for(int i=0;i<450;i++){
        turn((i%14)<7?1:-1);tick(simTime);pump(-2,i+2);
        if(ended())click();
    }
    start(Breakout,0);pump(-3,0);
    tick(simTime);assert(pump(-3,1)==0);
    click();simTime+=60;tick(simTime);pump(-3,2);
    assert(Brk::by>200.f && Brk::by<202.f);
    for(int i=0;i<550;i++){
        if(!Brk::launched || ended())click();
        turn((i%20)<10?1:-1);tick(simTime);pump(-3,3+i);
    }
    puts("Room and games passed");
}
