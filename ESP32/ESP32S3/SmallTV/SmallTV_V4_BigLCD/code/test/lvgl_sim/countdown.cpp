#include <cstdio>
#include <cassert>
#include <fstream>
#include <TFT_eSPI.h>
#include <lvgl.h>
#include "Display/paint.h"
#include "Display/ui.h"
#include "Love/panel.h"
#include "Love/home.h"

extern "C" {uint32_t simTime=10;}
TFT_eSPI tft;
TFT_eSprite canvas;

static std::vector<uint8_t> asset(const char *name)
{
	std::ifstream f(std::string("src/Display/assets/")+name+".bin",std::ios::binary);
	assert(f);
	return std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
}

static unsigned render(const Cards::View &v)
{
	Cards::draw(v);
	for(int n=0;n<40;n++){++simTime;Ui::tick();assert(!tft.writing);}
	assert(!memcmp(tft.buf,canvas.buf,sizeof(tft.buf)));
	return Ui::takeStats().pixels;
}

int main(int argc,char **argv)
{
	auto roomAssets=asset("home_assets");
	auto fonts=asset("uiFonts"), bg=asset("countdown"), symbols=asset("symbols");
	assert(Ui::begin());
	Paint::begin(canvas.getPointer(),{fonts.data(),nullptr,symbols.data(),nullptr,nullptr,bg.data(),nullptr,roomAssets.data()});
	Cards::View v;
	v.page=Cards::Countdown;
	v.topLabel="距离下班 · 17:30";v.bottomLabel="距离元旦";v.hint="单击设置";
	v.startText="08:30";v.endText="17:30";
	v.value="10:00:00";v.bottomValue="12天 00:00:00";
	render(v);
	unsigned peak=0;
	for(int i=0;i<101;i++){
		v.timerTick=true;
		v.percent=i;
		v.value=i%2?"09:59:59":"01:11:11";
		v.bottomValue=i%2?"11天 23:59:59":"10天 11:11:11";
		unsigned px=render(v);
		assert(px>0 && px<16000);
		if(px>peak)peak=px;
		auto prior=tft;
		v.timerTick=false;
		assert(render(v)==76800);
		assert(!memcmp(prior.buf,tft.buf,sizeof(tft.buf)));
	}
	v.timerTick=true;v.offWork=true;v.value="已下班！";assert(render(v)==76800);
	v.avatarFemale=true;assert(render(v)==76800);
	v.editing=true;v.editField=1;assert(render(v)==76800);
	v.editing=false;assert(render(v)==76800);
	Cards::leave();assert(render(v)==76800);
	HomeScene::State room;
	Cards::leave();
	HomeScene::draw(room);
	for(int i=0;i<40;i++){++simTime;Ui::tick();}
	assert(Ui::takeStats().pixels==76800);
	HomeScene::animate(simTime);
	for(int i=0;i<40;i++){++simTime;Ui::tick();}
	assert(Ui::takeStats().pixels==0);
	simTime+=320;
	HomeScene::animate(simTime);
	for(int i=0;i<40;i++){++simTime;Ui::tick();}
	assert(Ui::takeStats().pixels>0);
	HomeScene::leave();
	Ui::takeStats();
	if(argc>1 && !strcmp(argv[1],"--schedule")){
		std::ofstream out(".pio/day-scenes.raw",std::ios::binary);
		assert(out);
		v.timerTick=false;v.offWork=false;v.editField=0;
		v.value="03:30:00";v.bottomValue="10天 10:00:00";v.percent=61;
		for(int i=0;i<4;i++){
			if(i==2){
				v.offWork=true;v.percent=0;v.topLabel="距离上班 · 08:30";
				v.value="00:30:00";v.bottomValue="10天 16:00:00";
			}
			v.avatarFemale=Schedule::female(i%2==1);
			render(v);
			out.write((char*)tft.buf,sizeof(tft.buf));
		}
		Cards::leave();
		HomeScene::State scene;
		scene.status=2;scene.daysTogether=500;scene.weatherValid=true;scene.temp=24;scene.weatherKind=1;
		scene.started=simTime;
		for(int minute:{14*60,17*60+29,17*60+40,19*60,22*60}){
			scene.hour=minute/60;
			scene.setPeople(false,2,false,minute%60,1050,1080);
			scene.pose=Schedule::night(scene.hour)?Pet::Sleep:Pet::Idle;
			HomeScene::draw(scene);
			for(int i=0;i<40;i++){++simTime;Ui::tick();}
			const unsigned area=Ui::takeStats().pixels;
			printf("Scene %d pixels=%u\n",minute,area);fflush(stdout);
			if(minute==17*60+40)assert(area>=320*176 && area<320*240);
			else assert(area==320*240);
			assert(!memcmp(tft.buf,canvas.buf,sizeof(tft.buf)));
			if(minute==17*60+29)continue; // also test crossing 17:30 in the same hour
			if(scene.pose==Pet::Sleep){
				for(int i=0;i<24;i++){
					simTime+=120;
					HomeScene::animate(simTime);
					for(int j=0;j<40;j++){++simTime;Ui::tick();}
					assert(!memcmp(tft.buf,canvas.buf,sizeof(tft.buf)));
				}
			}
			out.write((char*)tft.buf,sizeof(tft.buf));
			if(minute==19*60){
				std::ofstream film(".pio/bedtime.raw",std::ios::binary);
				assert(film);
				for(int frame=0;frame<13;frame++){
					for(int y=113;y<171;y++)
						film.write((char*)&tft.buf[y][178],106*2);
					simTime+=310;
					HomeScene::animate(simTime);
					for(int i=0;i<40;i++){++simTime;Ui::tick();}
					assert(!memcmp(tft.buf,canvas.buf,sizeof(tft.buf)));
					Ui::takeStats();
				}
			}
		}
		// Confirm the same pair and both solo poses appear from either TV.
		scene.hour=19;scene.pose=Pet::Away;scene.trip=Pet::Outside;
		auto snapshot=[&](bool localB,int status){
			scene.status=status;
			scene.setPeople(localB,2,false,0,1050,1050);
			HomeScene::draw(scene);
			for(int i=0;i<40;i++){++simTime;Ui::tick();}
			assert(!memcmp(tft.buf,canvas.buf,sizeof(tft.buf)));
			return tft;
		};
		// Hold the ambient tick constant while changing sides.
		simTime+=350-simTime%350;
		const auto pair=snapshot(false,2),other=snapshot(true,2);
		const auto onlyA=snapshot(false,1),onlyB=snapshot(true,1);
		for(int y=132;y<149;++y){
			assert(!memcmp(&pair.buf[y][192],&other.buf[y][192],74*2));
			assert(!memcmp(&pair.buf[y][198],&onlyA.buf[y][198],24*2));
			assert(!memcmp(&pair.buf[y][235],&onlyB.buf[y][235],24*2));
		}
		assert(memcmp(&onlyA.buf[137][198],&onlyB.buf[137][198],24*2));
		assert(memcmp(&onlyA.buf[137][235],&onlyB.buf[137][235],24*2));
		HomeScene::leave();
	}
	lv_mem_monitor_t m{};lv_mem_monitor(&m);
	printf("Countdown peak=%u pixels, LVGL free=%u\n",peak,m.free_size);
}
