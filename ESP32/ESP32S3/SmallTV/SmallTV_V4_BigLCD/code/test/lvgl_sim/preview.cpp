// Actual LVGL output, with fixed readings and a simulated 320x240 ST7789.
#include <cstdio>
#include <lvgl.h>
#include <cassert>
#include <vector>
#include <fstream>
#include <TFT_eSPI.h>
#include "Display/ui.h"
#include "Display/paint.h"
#include "Clock/face.h"
#include "Love/notice.h"

extern "C"{uint32_t simTime=10;}
TFT_eSPI tft;
TFT_eSprite canvas;
using namespace Paint;
using namespace Desk;
static std::vector<uint8_t> readAsset(const char *path)
{
	std::ifstream file(path,std::ios::binary);
	assert(file);
	return std::vector<uint8_t>(std::istreambuf_iterator<char>(file),{});
}
static void snap(const char *name)
{
	for(int j=0;j<35;j++){++simTime;Ui::tick();}
	assert(memcmp(tft.buf,canvas.buf,sizeof(tft.buf))==0);
	std::ofstream file(std::string(".pio/")+name+".raw",std::ios::binary|std::ios::app);
	assert(file);
	file.write(reinterpret_cast<char *>(tft.buf),sizeof(tft.buf));
}
int main(int argc,char **)
{
	auto fonts=readAsset("src/Display/assets/uiFonts.bin"),scenes=readAsset("src/Display/assets/scenes.bin"),
		symbols=readAsset("src/Display/assets/symbols.bin"),faces=readAsset("src/Clock/assets/faces.bin"),
		rain=readAsset("src/Clock/assets/rain.bin"),
		countdown=readAsset("src/Display/assets/countdown.bin"),
		gameBg=readAsset("src/Display/assets/game_bg.bin");
	assert(Ui::begin());
	begin(canvas.getPointer(),{fonts.data(),scenes.data(),symbols.data(),faces.data(),rain.data(),
		countdown.data(),gameBg.data()});
	auto photo=readAsset("src/Display/assets/boot.bin");
	assert(photo.size()==sizeof(tft.buf));
	std::ofstream(".pio/couple.raw",std::ios::binary);
	image(photo.data());
	Ui::invalidate();
	snap("couple");
	assert(!memcmp(tft.buf,photo.data(),photo.size()));
	std::ofstream(".pio/clocks.raw",std::ios::binary);
	std::ofstream(".pio/menus.raw",std::ios::binary);
	for(int i=0;i<5;++i){
		auto t=menu[i].theme;
		Face::paper(t);
		Face::clock(t, i==0?16:i==1?8:i==2?21:i==3?10:18,28,"12月23日","周三");
		Face::sensors(t,"24.5","43.2");
		Face::weather(t,"浦东新区",i%2?"多云":"晴","优");
		Face::banner(t,"西北风  2级",false);
		Face::pose(t,0);
		snap("clocks");
	}
	Face::menuPage(0,5);snap("clocks");
	for(int i=0;i<6;i++){ Face::menuPage(i,5);snap("menus"); }
	using namespace Cards;
	std::ofstream(".pio/panels.raw",std::ios::binary);
	std::ofstream(".pio/game.raw",std::ios::binary);
	std::ofstream(".pio/more.raw",std::ios::binary);
	auto panel=[](View v,const char *name){
		Cards::draw(v);
		for(int i=0;i<240;i++){simTime++;Ui::tick();Cards::animate(simTime);}
		snap(name);
	};
	View v;
	v.page=Days;v.title="我们的纪念日";v.value="1534";v.detail="2022.10.12";v.hint="单击返回时钟";panel(v,"panels");snap("couple");
	v.page=Mail;v.title="心意卡片";v.value="我想你了";v.detail="对方在线";v.status=2;v.hint="单击选择";panel(v,"panels");
	v.page=Mail;v.title="互动灯光";v.value="海蓝";v.choice=8;v.hint="单击发送";panel(v,"panels");
	v.page=Game;v.choice=0;v.title="双机游戏";v.hint="单击选择";v.value="猜拳   /   摇骰子";panel(v,"panels");
	v.page=Link;v.title="设备配对";v.choice=0;panel(v,"panels");
	v.page=Light;v.title="屏幕亮度";v.value="68%";v.percent=68;v.detail="自动    114 lx";panel(v,"panels");
	v.page=Game;v.title="双机游戏";v.match=Choosing;v.choice=1;v.value="剪刀";v.hint="单击出拳";panel(v,"game");
	v.match=Waiting;v.mine=1;v.hint="长按取消";v.value="等待对方应战";panel(v,"game");
	v.match=Reveal;v.mine=1;v.theirs=2;v.result=1;v.value="你赢了";v.detail="剪刀";v.peerValue="布";v.hint="单击返回";panel(v,"game");
	v.dice=true;v.mine=4;v.theirs=6;v.result=-1;v.value="你输了";v.detail="4点";v.peerValue="6点";panel(v,"game");
	v=View();v.page=Mail;v.title="心意卡片";v.value="抱抱我";v.editing=true;v.choice=1;v.sticker=4;v.hint="单击发送";panel(v,"game");
	v.popup=true;v.title="给你的信";v.value="我下班啦";v.sticker=8;v.hint="单击回复";panel(v,"game");
	v=View();v.page=Mail;v.title="互动灯光";v.choice=7;v.value="玫红";v.hint="单击选择";panel(v,"more");
	v.choice=9;v.value="蜜糖";v.hint="单击发送";panel(v,"more");
	v.page=Light;v.title="屏幕亮度";v.value="100%";v.percent=100;v.detail="手动    -- lx";v.hint="单击保存";panel(v,"more");
	for(int i=0;i<3;i++){Face::wifi(i,"Home WiFi",0); if(!i)Face::wifi(i,"",100);snap("more");}
	// A notification can arrive over an unrelated screen. In particular a
	// timeout must not be repainted by the lobby or brightness animations.
	std::ofstream(".pio/replies.raw",std::ios::binary);
	auto reply=[&](Notice source,Page expected,const char *value,int color){
		View msg;
		msg.page=Clock; msg.choice=5;
		source.apply(msg);
		assert(msg.popup && msg.page==expected && msg.choice==color);
		msg.title="消息提示";msg.value=value;msg.hint="单击关闭";
		panel(msg,"replies");
		auto first=tft;
		for(int i=0;i<1660;++i){++simTime;Ui::tick();Cards::animate(simTime);}
		for(int i=0;i<35;++i){++simTime;Ui::tick();}
		assert(!memcmp(tft.buf,canvas.buf,sizeof(tft.buf)));
		if(expected==Game || expected==Light)
			assert(!memcmp(tft.buf,first.buf,sizeof(tft.buf)));
	};
	reply(Notice(Game),Game,"对方未应战",0);
	reply(Notice(Link),Link,"服务未连接",0);
	reply(Notice(Light),Light,"保存失败",0);
	reply(Notice(Rose),Mail,"已发送等待回复",7);
	reply(Notice(Ocean),Mail,"对方已读",8);
	reply(Notice(Gold),Mail,"暂未回复",9);
	// Check real, incremental updates, including the outermost glyphs.
	Cards::leave();
	for (int i=0;i<5;i++){
		auto t=menu[i].theme;
		Face::paper(t);
		Face::weather(t,"呼和浩特市","小雨转多云","轻度");
		Face::clock(t,23,59,"12月31日","周四");
		Face::sensors(t,"-12.5","100.0");
		Face::banner(t,"大风蓝色预警",true);
		for(int k=0;k<40;k++){++simTime;Ui::tick();}
		Face::weather(t,"上海","晴","优");
		Face::clock(t,0,0,"1月1日","周五");
		Face::sensors(t,"--","--");
		Face::banner(t,"-- lx",false);
		Face::separator(t,162);
		for(int k=0;k<40;k++){++simTime;Ui::tick();}
		assert(!memcmp(tft.buf,canvas.buf,sizeof(tft.buf)));
		auto updated=tft;
		Face::paper(t);
		Face::weather(t,"上海","晴","优");
		Face::clock(t,0,0,"1月1日","周五");
		Face::sensors(t,"--","--");
		Face::banner(t,"-- lx",false);
		Face::separator(t,162);
		assert(!memcmp(updated.buf,canvas.buf,sizeof(tft.buf)));
	}
	for(int i=0;i<7;i++){
		v=View(); v.page=Mail; v.editing=true; v.sticker=3+i%6;
		v.choice=i; v.title="心意卡片"; v.hint="单击发送"; v.value="记得喝水";
		Cards::draw(v);
		for(int k=0;k<320;k++){++simTime;Cards::animate(simTime);Ui::tick();}
		for(int k=0;k<32;k++){++simTime;Ui::tick();}
		assert(!memcmp(tft.buf,canvas.buf,sizeof(tft.buf)));
	}
	const Page cardPages[]={Countdown,Link,Mail,Game,Days,Light};
	for(int i=0;i<36;i++){
		v=View();v.page=cardPages[i%6];v.title="屏幕亮度";v.value="60%";v.percent=60;
		Ui::slide(i%3==0?-1:1); Cards::draw(v);
		for(int j=0;j<47;j++){++simTime;Cards::animate(simTime);Ui::tick();}
	}
	for(int j=0;j<360;j++){++simTime;Cards::animate(simTime);Ui::tick();}
	assert(!memcmp(tft.buf,canvas.buf,sizeof(tft.buf)));
	lv_mem_monitor_t mem{};lv_mem_monitor(&mem);
	printf("Renderer OK, LVGL peak %lu, free %lu bytes\n",(unsigned long)mem.max_used,(unsigned long)mem.free_size);
	if(argc==1)return 0;
	std::ofstream film(".pio/motion.raw",std::ios::binary);
	auto show=[&](int frames){
		for(int f=0;f<frames;f++){
			for(int ms=0;ms<40;ms+=5){simTime+=5;Cards::animate(simTime);Ui::tick();}
			film.write(reinterpret_cast<char*>(tft.buf),sizeof(tft.buf));
		}
	};
	Cards::leave();
	Face::paper(Tide);
	Face::clock(Tide,21,28,"12月23日","周三");
	Face::sensors(Tide,"24.5","43.2");
	Face::weather(Tide,"浦东新区","晴","优");
	Face::banner(Tide,"西北风  2级",false);
	show(24);
	auto next=[&](int frames){Ui::slide(1);Cards::draw(v);show(frames);};
	v=View();v.page=Days;v.title="我们的纪念日";v.value="1534";v.detail="2022.10.12";v.hint="单击返回时钟";next(32);
	v.page=Mail;v.title="心意卡片";v.value="我想你了";v.detail="对方在线";v.status=2;v.hint="单击选择";next(20);
	v.editing=true;v.sticker=3;v.hint="单击发送";Cards::draw(v);show(13);
	v.choice=1;v.value="抱抱我";v.sticker=4;Cards::draw(v);show(18);
	v=View();v.page=Mail;v.choice=7;v.title="互动灯光";v.value="玫红";v.hint="单击选择";next(19);
	v.editing=true;v.hint="单击发送";v.choice=8;v.value="海蓝";Cards::draw(v);show(14);
	v.choice=9;v.value="蜜糖";Cards::draw(v);show(14);
	v=View();v.page=Game;v.title="双机游戏";v.hint="单击选择";v.value="猜拳   /   摇骰子";v.status=2;next(22);
	v.match=Choosing;v.value="石头";v.hint="单击出拳";Cards::draw(v);show(11);
	v.choice=1;v.value="剪刀";Cards::draw(v);show(13);
	v.match=Waiting;v.mine=1;v.hint="长按取消";v.value="等待对方应战";Cards::draw(v);show(16);
	v.match=Reveal;v.theirs=2;v.result=1;v.value="你赢了";v.detail="剪刀";v.peerValue="布";v.hint="单击返回";Cards::draw(v);show(24);
	v=View();v.page=Link;v.title="设备配对";v.detail="对方在线";v.status=2;v.hint="单击选择";next(28);
	v.page=Light;v.title="屏幕亮度";v.value="68%";v.percent=68;v.detail="自动    114 lx";next(22);
	v.value="40%";v.percent=40;v.detail="手动    114 lx";v.hint="单击保存";Cards::draw(v);show(12);
	v.value="80%";v.percent=80;Cards::draw(v);show(20);
	return 0;
}
