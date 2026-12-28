#include "Board/diagnostics.h"
#include "companion.h"
#include "Encoder/rotaryStep.h"

namespace Companion {
using namespace Pet;
namespace {
    Record pet, saved;
    Trip trip;
    Touch touch;
    Menu menu=Browse;
    Pose response=Idle;
    int choice=0,food=0,energy=80;
    uint32_t actionAt,actionTime,decayAt,energyAt,interactionAt,saveAt,changeAt;
    uint32_t lastStroke[2]{}, lastLegacy, lastMemory;
    bool side, changed, chime, memoryValid, strokeValid[2]{};
    const char *line="", *memory="";
    const char *letters[]={"想你啦","抱抱你","记得喝水","早点休息"};
    const char *snacks[]={"开饭啦","鱼干真香","最爱罐头","冻干好香"};

    void note(Pose pose,const char *text,uint32_t duration=4200){
        actionAt=millis(); actionTime=duration; response=pose; line=text;
    }
    void remember(const char *text){
        memory=text; lastMemory=millis(); memoryValid=true;
    }
    void modified(){
        changeAt=millis();
        if(!changed)saveAt=changeAt;
        changed=true;
    }
    void showCare(int a,bool remote){
        const uint32_t now=millis();
        interactionAt=now;
        if(a<=Treat){
            food=a;
            note(Eating,remote?"TA刚来喂叮当":snacks[a]);
            remember(remote?"TA给我带了好吃的":"吃饱啦，去走走");
            energy=limit(energy+8,0,100);
        }else if(a==Rub){
            lastStroke[remote]=now; strokeValid[remote]=true;
            if(strokeValid[!remote] && now-lastStroke[!remote]<8000){
                note(Together,"你们都在，真好！",6000);
                remember("最爱你们两个");
                strokeValid[0]=strokeValid[1]=false;
            }else{
                note(Enjoy,remote?"TA刚摸了摸我":"再摸一会嘛");
                remember(remote?"想再蹭蹭TA":"最喜欢摸头啦");
            }
        }else{
            energy=limit(energy-12,0,100);
            note(Pounce,remote?"TA陪我玩啦":"抓到啦！");
            remember(remote?"刚和TA玩累啦":"再玩一次吧");
        }
        if(remote)chime=true;
    }
    void care(int a){
        pet.add(side,a);
        modified();
        showCare(a,false);
        sendPet(pet,a+1);
    }
    void back(){
        if(trip.state==Outside)note(Arrive,"叮当回来啦");
        else if(trip.state==Hosting)note(Idle,"下次再来玩");
        else note(Idle,"没接通，留在家");
        trip.reset();
    }
}

void resetMenu(){menu=Browse;choice=0;touch=Touch{};}
bool pinkLight(){return menu==Stroke || (actionTime && (response==Together || response==Enjoy));}
bool takeChime(){bool c=chime; chime=false;return c;}
void switchSide(bool sideB){
    side=sideB; trip=Trip{}; lastLegacy=0;
    strokeValid[0]=strokeValid[1]=false;
    resetMenu(); actionTime=0; memoryValid=false;
}

void begin(Preferences &store,bool sideB){
    switchSide(sideB);
    if(!store.isKey("petV2") || store.getBytesLength("petV2")!=sizeof(pet) ||
       store.getBytes("petV2",&pet,sizeof(pet))!=sizeof(pet) || !pet.valid()){
        pet=Record{};
        pet.hunger=limit(store.getUChar("pethun",75),0,100);
        pet.mood=limit(store.getUChar("petmoo",80),0,100);
        pet.love=limit(store.getUChar("petlov",50),0,100);
    }
    saved=pet;
    decayAt=energyAt=interactionAt=millis();
}
void sync(){sendPet(pet,0);}
void turn(int delta,uint32_t at){
    if(menu==Stroke || menu==Wand)touch.move(menu,delta,at);
    else choice=rotaryIndex(choice,delta,4);
}
bool click(bool online){
    const uint32_t now=millis();
    if(trip.state==Outside || trip.state==Calling){
        sendSignal(PetReturn,trip.id);back();resetMenu();return false;
    }
    switch(menu){
    case Browse:
        menu=Actions;choice=0;actionTime=0;return true;
    case Actions:
        if(choice==3 && trip.state==Hosting){
            sendSignal(PetReturn,trip.id);back();break;
        }
        menu=Menu(Food+choice); choice=0; touch=Touch{};touch.last=now;
        return true;
    case Food:
        if(pet.hunger>=98)note(Refuse,"吃不下啦");
        else care(choice);
        break;
    case Stroke:
        if(touch.fast && now-touch.last<850)note(Shy,"慢慢来嘛");
        else care(Rub);
        break;
    case Wand:
        if(now-touch.last<350){
            note(Chase,"差一点！停稳再抓",1300);
            return true;
        }
        care(Catch);break;
    case Letter:
        if(!online)note(Idle,"TA离线，留在家");
        else{
            const uint32_t token=(esp_random()&0xfffffffcu)|4u|unsigned(choice);
            if(sendSignal(PetVisit,token)){
                trip.call(token,now);
                note(Idle,"等TA开门",6000);
            }else note(Idle,"没接通，留在家");
        }
        break;
    }
    resetMenu();return false;
}

bool receive(const Packet &p){
    const uint32_t now=millis();
    if(p.kind==PetSync){
        if(!p.record.valid() || p.id>ActionsCount)return false;
        const bool live=p.id && int16_t(p.record.count[!side][p.id-1]-pet.count[!side][p.id-1])>0;
        if(!pet.merge(p.record,side))return false;
        modified();
        if(live)showCare(p.id-1,true);
        if(!side)sync();
        return true;
    }
    if(!p.id)return false;
    if(p.kind>=PetFeed && p.kind<=PetPlay){
        if(lastLegacy==p.id)return false;
        lastLegacy=p.id;
        int a=p.kind==PetFeed?Meal:p.kind==PetPet?Rub:Catch;
        pet.add(!side,a);modified();showCare(a,true);return true;
    }
    if(p.kind==PetVisit){
        bool repeat=trip.state==Hosting;
        if(!trip.accept(p.id,side,now))return false;
        sendSignal(PetAck,p.id);
        if(!repeat){
            note(Arrive,letters[p.id&3],8000);
            remember(letters[p.id&3]);chime=true;
        }
        return !repeat;
    }
    if(p.kind==PetAck && trip.ack(p.id,now)){
        note(Depart,"去找TA啦",2200);return true;
    }
    if(p.kind==PetReturn && p.id==trip.id){back();return true;}
    return false;
}

bool update(uint32_t now,bool online,Preferences &store){
    bool refresh=false;
    if(actionTime && elapsed(now,actionAt,actionTime)){actionTime=0;refresh=true;}
    if(memoryValid && elapsed(now,lastMemory,90000)){memoryValid=false;refresh=true;}
    for(int i=0;i<2;++i)if(strokeValid[i] && elapsed(now,lastStroke[i],8000))strokeValid[i]=false;
    if(trip.expired(now,online)){
        if(online)sendSignal(PetReturn,trip.id);
        back();refresh=true;
    }else if(trip.state==Calling && elapsed(now,trip.retry,1500)){
        sendSignal(PetVisit,trip.id);trip.retry=now;
    }
    if(elapsed(now,energyAt,300000)){
        energyAt=now;energy=limit(energy+5,0,100);refresh=true;
    }
    if(elapsed(now,decayAt,1800000)){
        decayAt=now;
        if(pet.hunger>10 || pet.mood>10){
            pet.hunger=limit(pet.hunger-2,10,100);pet.mood=limit(pet.mood-1,10,100);
            modified();refresh=true;
        }
    }
    if(changed && (elapsed(now,changeAt,8000) || elapsed(now,saveAt,60000))){
        if(!memcmp(&pet,&saved,sizeof(pet)) || store.putBytes("petV2",&pet,sizeof(pet))==sizeof(pet)){
            saved=pet; changed=false;
        }else{
            saveAt=changeAt=now;
            TV_LOG("[PET] save delayed\n");
        }
    }
    return refresh;
}

void fill(HomeScene::State &s,uint32_t now){
    s.pose=Idle; s.bubble="";
    s.menu=menu; s.choice=choice; s.touch=touch; s.trip=trip.state;
    s.hunger=pet.hunger; s.love=pet.love; s.mood=pet.mood; s.energy=energy;
    s.food=food; s.started=actionTime?actionAt:0; s.idleMs=now-interactionAt;
    if(actionTime){s.pose=response;s.bubble=line;}
    else if(memoryValid)s.bubble=memory;
    if(trip.state==Outside && s.pose!=Depart){s.pose=Away;s.bubble="叮当在TA家";}
    else if(trip.state==Hosting && !actionTime){s.bubble=letters[trip.id&3];}
    if(menu==Stroke)s.pose=Enjoy;
    if(menu==Wand)s.pose=s.pose==Chase?Chase:Idle;
}
}
