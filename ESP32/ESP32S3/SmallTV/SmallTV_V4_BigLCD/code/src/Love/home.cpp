#include "Board/diagnostics.h"
#include "home.h"
#include "routine.h"
#include "Display/regions.h"
#include "Display/paint.h"
#include "Display/bed.h"
#include "Display/ui.h"
#include <Arduino.h>
#include <cstdio>

namespace HomeScene
{
using namespace Paint;
namespace
{
	using namespace HomeAssets;
	constexpr Color kIvory = 0xfff8ea;
	constexpr Color kSoft = 0xb8cde4;
	constexpr Color kCyan = 0x3be0ff;
	constexpr Color kPink = 0xff7597;
	constexpr Color kGreen = 0x5ee88a;
	constexpr Color kGold = 0xffcc5c;

	State current{};

	const uint8_t *asset(size_t offset) { return data.home ? data.home+offset : nullptr; }
	const uint8_t *bgPtr(int idx) { return asset(idx*screenBytes); }
	const uint8_t *deskPtr(bool b) { return asset(deskOffset + b*deskBytes); }
	const uint8_t *bedPtr(bool b) { return asset(bedOffset + b*2*Bed::bytes); }
	const uint8_t *catPtr(int idx) { return asset(catOffset + idx*catBytes); }

	bool isNight() { return Schedule::night(current.hour); }
	bool isRainOrSnow() { return current.weatherKind == 3 || current.weatherKind == 4; }
	bool present(bool b) { return current.status==2 || current.sideB==b; }
	Schedule::Activity activity(bool b) { return b?current.b:current.a; }

	// Keep the same room layout on both displays. B is at the rear desk,
	// A at the front desk. The two pillow positions are also independent.
	int background();

	void drawCouple()
	{
		for(int i=1;i>=0;--i){
			const bool b=i==1;
			if(!present(b))continue;
			if(activity(b)==Schedule::Activity::Work){
				sprite(deskPtr(b),b?78:50,b?104:122,deskSize,deskSize,b?64:68);
			}else{
				const Bed::Position at(b);
				box(at.x+4,at.y+9,34,26,7,0x422821,90);
				bedOccupant(bedPtr(b),b,activity(b)==Schedule::Activity::Sleep,background());
			}
		}
	}

	void drawTopBar()
	{
		box(0, 0, 320, 28, 0, 0x091326, 180);
		text("叮当的家", 12, 14, Body, kIvory);

		char wbuf[24];
		if (current.weatherValid)
		{
			const char *wName = current.weatherKind == 3 ? "雨"
							  : current.weatherKind == 4 ? "雪"
							  : current.weatherKind == 2 ? "阴"
														 : "晴";
			snprintf(wbuf, sizeof(wbuf), "%s %d°C", wName, int(current.temp));
		}
		else
		{
			snprintf(wbuf, sizeof(wbuf), "--°C");
		}
		box(100, 4, 72, 20, 9, 0x162640, 210);
		text(wbuf, 136, 14, Body, kIvory, Center);

		const Color stCol = current.status == 2 ? kGreen : current.status == 1 ? kGold : 0x8a9ab0;
		dot(186, 14, 4, stCol);
		if (current.status == 2 && current.peerWeather > 0)
		{
			char pbuf[24];
			if (current.peerWeather == 3) snprintf(pbuf, sizeof(pbuf), "TA那边有雨");
			else if (current.peerWeather == 4) snprintf(pbuf, sizeof(pbuf), "TA那边下雪");
			else snprintf(pbuf, sizeof(pbuf), "TA %d°C", int(current.peerTemp));
			fit(pbuf, 196, 14, 114, Body, current.peerWeather >= 3 ? kCyan : kSoft);
		}
		else
		{
			text(current.status == 2 ? "对方在线" : current.status == 1 ? "等待对方" : "未连接", 308, 14, Body, kSoft, Right);
		}
	}

	void drawStatusCard()
	{
		constexpr int cx = 8, cy = 34, cw = 104, ch = 56;
		box(cx - 1, cy - 1, cw + 2, ch + 2, 9, kIvory, 42);
		box(cx, cy, cw, ch, 8, 0x0b1628, 195);
		constexpr const char *labels[3] = {"饱食", "心情", "亲密"};
		constexpr Color cols[3] = {kGreen, kPink, kGold};
		const uint8_t vals[3] = {current.hunger, current.mood, current.love};
		for (int i = 0; i < 3; ++i)
		{
			const int ry = cy + 11 + i * 17;
			text(labels[i], cx + 7, ry, Small, kIvory);
			box(cx + 38, ry - 3, 58, 6, 3, 0x22344f);
			const int fw = (58 * min<int>(100, vals[i])) / 100;
			if (fw > 0) box(cx + 38, ry - 3, max(4, fw), 6, 3, cols[i]);
		}
	}

	// Static furniture and avatars are cached once. The animated region ends
	// above the controls, so moving paws never erase a menu or page marker.
	constexpr int top=28,bottom=204;
	uint8_t *base=nullptr;
	Ui::Regions<10> prior;
	Ui::Regions<9> ambient;
	uint32_t lastAir=0;
	const char *shownBubble=nullptr;
	int lastWidth=0;
	Routine cat;
	bool active=false, greeted=false;
	uint32_t lastFrame=0;
	int background(){
		return isNight()?2:(isRainOrSnow() || current.hour>=17)?1:0;
	}
	void paper(int y,int height){
		const auto *bg=bgPtr(background());
		if(bg) image(bg+640*y,0,y,320,height);
		else box(0,y,320,height,0,0x162238);
	}
	void room(){
		paper(top,bottom-top);
		if(current.daysTogether>=100)sprite(asset(lightsOffset),196,60,lightW,lightH);
		if(current.daysTogether>=365)sprite(asset(flowerOffset),144,96,flowerSize,flowerSize);
		drawCouple();
		drawStatusCard();
		if(base)copyRegion(base,0,top,320,bottom-top);
	}
	void footer(){
		using namespace Pet;
		paper(bottom,36);
		box(0,bottom,320,36,0,0x0b1628,226);
		if(current.menu==Browse){
			const char *hint=current.trip==Outside?"单击接叮当回家":current.trip==Calling?"单击取消串门":
				current.trip==Hosting?"叮当来做客啦":"单击和叮当互动";
			dot(17,222,4,kGold);
			text(hint,28,222,Body,kIvory);
			pager(306,222,current.pageIndex,current.pageCount,kIvory,kGold);
		}else if(current.menu==Wand || current.menu==Stroke){
			text(current.menu==Stroke?"来回轻转摸头 · 单击完成":"旋转逗猫 · 停稳单击扑抓",160,222,Body,kIvory,Center);
		}else{
			const char *actions[]={"喂食","摸头","陪玩",current.trip==Hosting?"送回家":"串门"};
			const char *foods[]={"猫粮","小鱼干","罐头","冻干"};
			const char *letters[]={"想你啦","抱抱你","喝水","早休息"};
			for(int i=0;i<4;++i){
				const bool chosen=i==current.choice;
				int x=5+78*i;
				box(x,208,75,28,8,chosen?kGold:0x263650);
				text(current.menu==Actions?actions[i]:current.menu==Food?foods[i]:letters[i],
					x+37,222,Body,chosen?0x261c22:kIvory,Center);
			}
		}
	}
	void heart(int x,int y,int r){
		dot(x-r,y,r+1,kPink);dot(x+r,y,r+1,kPink);
		line(x-r,y,x,y+r+2,r+2,kPink);line(x+r,y,x,y+r+2,r+2,kPink);
	}
	void bubble(const char *msg){
		// A stable label stays above the play area. Avoid refreshing the
		// entire text band at the cat's frame rate.
		if(shownBubble==msg && base)return;
		const int w=msg && *msg?min(190,max(76,width(msg,Body)+20)):0;
		const int span=max(lastWidth,w);
		if(span){
			int left=210-span/2-1;
			if(base)image(base+2*((34-top)*320+left),left,34,span+2,26,320);
			Ui::invalidate(left,34,span+2,26);
		}
		shownBubble=msg;
		lastWidth=w;
		if(!w)return;
		const int x=210-w/2;
		box(x,35,w,24,11,0xffdaac,245);
		box(x+1,36,w-2,22,11,0x31263b);
		fit(msg,210,47,w-12,Body,kIvory,Center);
	}
	void bowl(int x,int portion,int food){
		const Color colors[]={0xdf8939,0x63c2e3,0xee7962,0xf7c76c};
		for(int i=0;i<portion;i++)dot(x-8+(i%4)*5,190-(i/4)*4,3,colors[food]);
		box(x-13,191,26,9,4,0xc55544);
		box(x-15,189,30,4,2,kIvory);
		dot(x,195,2,kGold);
		prior.add(x-17,176,34,27);
	}
	// Eyelids, reflected screen light and fingertips use the ambient clock.
	int swipe(unsigned phase){return phase%6==0?-1:phase%6==1?0:2;}
	void bedside(bool b,uint32_t tick,bool refresh){
		if(!present(b) || activity(b)==Schedule::Activity::Work)return;
		Bed::Position at(b);
		const unsigned phase=tick+(b?7:0),previous=lastAir+(b?7:0);
		if(activity(b)==Schedule::Activity::Sleep){
			const int lift=(phase/2)%4;
			const int x=at.faceX(),y=at.y-4;
			text("z",x-4,y-lift,Small,kSoft,Center);
			text("Z",x+5,y-8-lift,Small,kIvory,Center,0,160);
			ambient.add(x-11,y-23,25,33);
			if(refresh && lift!=int((previous/2)%4))Ui::invalidate(x-11,y-23,25,33);
			return;
		}
		const int x=at.faceX(),y=at.faceY();
		const int thumb=swipe(phase);
		const bool scroll=thumb!=swipe(previous);
		if(phase%13==0)bedOccupant(bedPtr(b),b,false,background(),true);
		if(thumb<2)dot(x+at.dir*2,y+3,5,0xb9e7ff,thumb<0?48:22);
		ambient.add(x-7,y-3,14,11);
		if(refresh && (scroll || (phase%13==0)!=(previous%13==0)))
			Ui::invalidate(x-7,y-3,14,11);
		const int tx=at.phoneX()+at.dir*2,ty=at.phoneY();
		if(thumb<2)line(tx,ty+2,tx,ty+thumb,2,0xffc99c,205);
		ambient.add(tx-2,ty-3,5,8);
		if(refresh && scroll)Ui::invalidate(tx-2,ty-3,5,8);
	}

	void air(uint32_t tick){
		if(isRainOrSnow()){
			bool rain=current.weatherKind==3;
			for(unsigned i=0;i<10;i++){
				int x=126+(i*19+tick*(rain?5:2))%66;
				int y=66+(i*17+tick*(rain?9:3))%54;
				if(rain)line(x,y,x-2,y+7,1,0x9ed8ff,160);
				else dot(x,y,2,kIvory,206);
			}
			ambient.add(120,63,76,66);
		}
		if(background()!=0){
			int a=34+int(tick%5)*5;
			dot(82,114,24,current.lampRgb,a); dot(82,114,12,current.lampRgb,a+22);
			ambient.add(57,89,50,50);
			if(current.daysTogether>=100){
				for(int x:{212,248,284}){
					int y=x==248?92:82;
					dot(x,y,5,kGold,(tick&1)?85:40);ambient.add(x-6,y-6,12,12);
				}
			}
		}
	}

	// All cat coordinates are relative to the floor between y=196 and 202.
	// Small procedural details use the same palette as the original four poses.
	void actors(uint32_t ms){
		using namespace Pet;
		cat.advance(current,ms);
		const Pose p=cat.pose;
		uint32_t age=ms-cat.since;
		int n=int((age/90)%120), beat=n%8, wave=beat<4?beat:8-beat;
		int stride=(beat<4?beat-2:6-beat);
		int x=cat.x,y=201,w=54,h=53+wave/2,tilt=0,index=0;
		bool right=cat.right;
		bool walking=cat.travelling() && current.menu!=Wand;
		const char *msg=current.pose!=Idle || current.started || current.trip!=Home?current.bubble:"";
		const auto &t=current.touch;
		const bool stroking=current.menu==Stroke;
		const bool wand=current.menu==Wand;
		bool flick=stroking && t.fast && ms-t.last<850;
		if(p==Away){bubble(current.bubble);return;}
		if(wand){
			const int tx=t.toy;
			int ty=104+wave*(t.pace==2?4:2);
			int handle=limit(tx+30,36,301);
			line(handle,71,tx,ty,1,kIvory);
			line(handle-3,67,handle+4,75,4,0xc88643);
			dot(tx,ty,5,kGold);line(tx-1,ty,tx-8,ty-8,4,kPink);
			line(tx,ty,tx+5,ty-10,3,kCyan);
			prior.add(tx-12,63,54,71);
			right=cat.right;
			tilt=limit((tx-x)/5,-6,6);
			if(p==Chase)msg=current.bubble;
			else if(ms-t.last>=350){h=44+wave;msg="准备好了！";}
			else msg="追上你啦";
			walking=cat.travelling();
		}else if(stroking){
			index=flick?0:2;
			tilt=flick?6:t.direction*wave;
			if(flick){x+=16;msg="轻一点嘛";}
			else if(t.strokes>=12){
				index=1;h=51;right=(age/850)&1;msg="舒服到睡着啦";
			}else if(t.strokes>=6 || (current.love>=85 && t.strokes>=4)){
				h=46;w=60;msg="摸摸小肚子";
				
			}else msg=t.strokes?"再蹭一蹭":"慢慢转动旋钮";
		}else if(p==Pounce){
			int a=int(min<uint32_t>(age,640));
			y-=a*(640-a)/1650;
			index=age<640?0:2;
			tilt=age<500?5:0;
			int tx=limit(x+9,30,290);
			dot(tx,min(193,105+a/7),5,kGold);
			prior.add(tx-7,98,15,103);
		}else if(p==Depart || p==Arrive){
			const int door=272;
			box(door,110,46,93,5,0x522e27);box(door+4,114,38,88,2,0x31263b);
			box(door+6,116,8+int(min<uint32_t>(age/75,22)),86,2,0xb17448);
			dot(door+11,159,2,kGold);prior.add(270,108,50,96);
			if(p==Depart && age>=1800){bubble(msg);return;}
			if(p==Arrive && age>1600)index=2;
		}else if(!walking){
			switch(p){
			case Sleep: case Cold: case Sun: case Hot:
				index=1;w=p==Hot?66:55;h=p==Hot?39:51+wave/2;
				if(p==Sleep){right=(age/8000)&1; text("Zzz",x-41,175-wave,Small,kIvory);}
				if(p==Sun){msg="晒晒太阳";dot(x,173,29,kGold,32);}
				if(p==Cold)msg="被窝好暖";
				if(p==Hot)msg="地板真凉快";
				break;
			case Roll: index=1;right=(n/7)&1;tilt=(wave-2)*4;w=58;break;
			case Wash: index=2;tilt=wave-2;msg="洗洗脸";break;
			case Stretch: w=54+wave*3;h=55-wave*3;msg="伸个懒腰";break;
			case Enjoy: case Together: case Nuzzle:
				index=2;tilt=(wave-2)*2;
				if(p==Nuzzle)msg="来蹭蹭你";
				break;
			case Rain:index=3;msg="下雨了";break;
			case Snow: y-=wave*3;msg="追雪花";break;
			case Window: y=151; w=h=42;msg="窗外有小鸟";break;
			case Thunder:index=1;x+=n%2;msg="打雷了，抱抱";break;
			case Sulk: index=1;right=true;msg="哄哄我嘛";break;
			case Shy:case Refuse:tilt=(wave-2)*4;break;
			case Eating:case Snack:
				tilt=-wave;h=51-wave*3;
				if(age>2800){index=2;h=54;}
				if(p==Snack)msg="偷吃一口";
				break;
			case Hungry:msg="肚子饿啦";break;
			case Ask:index=2;msg=*current.bubble?current.bubble:"来陪我玩吧";break;
			case Tail:tilt=wave-2;break;
			case Box:h=48-wave*4;msg="找得到我吗";break;
			default:break;
			}
		}
		if(p==Yarn || p==Butterfly){
			const int tx=cat.toy;
			if(p==Yarn){
				dot(tx,191,10,kPink);
				for(int k=-1;k<2;++k)line(tx-6,193+k*4,tx+5,188+k*4,1,0xffd1be);
				line(tx+5,196,tx+18,199,2,kPink);
				prior.add(tx-12,178,34,25);
			}else{
				int ty=120+wave*5;
				dot(tx-4,ty,3+wave,kGold);dot(tx+4,ty,3+wave,kPink);
				line(tx,ty-4,tx,ty+5,2,0x713654);
				prior.add(tx-13,110,26,41);
				if(cat.resting){
					const int a=int(min<uint32_t>(ms-cat.stopped,350));
					y-=a*(350-a)/1200;
				}
			}
		}
		x=limit(x,36,284);
		const bool running=index==0 && !stroking && p!=Pounce &&
			(walking || wand || cat.pursuit() || p==Walk || p==Tail || p==Idle);
		const int crouch=cat.preparing(ms) || (cat.resting && ms-cat.stopped<130) ||
			(wand && !walking && ms-t.last>=350)?4:0;
		const int shadow=limit(20-(201-y)/5,10,20);
		box(x-shadow,195,2*shadow,7,4,0x39223f,shadow*3);
		if(running){
			// CatMotion uses the same floor and gait phase through stops and turns.
			runningCat(catPtr(0),x,y,cat.facing,cat.stride,cat.speed,crouch,stride);
		}else{
			catFrame(catPtr(index),x,y,w,h,right,index==0?stride*2:0,tilt,index==0);
		}
		if(stroking && !flick && index==2 && h==46){
			dot(x,190,10,0xffe7c1);
			for(int sign:{-1,1}){
				dot(x+sign*9,191-wave,5,0xffeee2);
				dot(x+sign*9,191-wave,3,0xe59b88);
			}
		}
		if(stroking && !flick){
			const int hx=x+t.direction*6+wave-2;
			const int hy=(index==1?160:201-h-3)+wave;
			box(hx-9,hy-7,17,12,5,0xffcca0);
			for(int k=-1;k<3;++k)line(hx+k*4,hy,hx+k*4,hy+5-(k&1),3,0xffdfc7);
			box(hx-10,hy-9,18,4,2,kPink);
		}
		const int high=running?y-52:min(y-h-3,130);
		prior.add(x-43,high,86,bottom-high);
		if(p==Eating || p==Snack || p==Hungry){
			int portion=p==Hungry?0:limit(12-int(age/240),0,12);
			bowl(p==Eating?113:62,portion,p==Eating?current.food:1);
			if(age>2900 && age<3750)dot(x-1,174+wave/2,3,kPink);
		}
		if(!walking && p==Wash){
			dot(x-9,171-wave*3,5,0xffedce);dot(x-9,171-wave*3,3,0xe7a58d);
		}
		if(!walking && p==Stretch)dot(x-12,184+wave,2+wave/2,0x943e47);
		if(!walking && p==Cold){
			box(x-30,185,60,17,6,0xaa684f);line(x-28,186,x+28,186,4,kIvory);
		}
		if(!walking && p==Box){
			box(x-30,181,60,21,2,0xa26137);box(x-32,179,64,5,2,0xe0aa66);
			box(x-5,184,10,18,1,0xf0bc7c);heart(x,190,2);
		}
		if(p==Arrive || p==Depart){
			box(x-10,180,20,14,2,kIvory);line(x-10,180,x,187,1,kPink);
			line(x,187,x+9,180,1,kPink);heart(x,186,2);
		}
		if(p==Together || p==Nuzzle || (p==Enjoy && !flick) || (p==Eating && age>2900)){
			heart(x,134-wave*3,3);prior.add(x-10,114,20,30);
			if(p==Together){
				heart(x-27,125+wave*2,3);heart(x+27,125-wave*2,3);
				prior.add(x-36,111,72,34);
			}
		}
		if(current.pose==Idle && (current.started || current.trip==Hosting) && *current.bubble && current.menu==Browse)msg=current.bubble;
		if(current.menu==Food)msg="选好后单击喂食";
		if(current.menu==Letter)msg="带一句话给TA";
		if(current.menu==Actions)msg="长按返回";
		bubble(msg);
	}

	template<int N> void restore(const Ui::Regions<N> &areas){
		for(int i=0;i<areas.count;++i){
			auto r=areas.list[i];
			image(base+2*((r.y-top)*320+r.x),r.x,r.y,r.r-r.x,r.b-r.y,320);
		}
	}

	void frame(uint32_t now,bool full){
		Ui::Regions<10> dirty=prior;
		if(full){
			shownBubble=nullptr;
			lastWidth=0;
		}else if(base){
			restore(prior);
			restore(ambient);
		}else room();
		prior.count=ambient.count=0;
		// Recompose under moving toys, but only transfer separate window and
		// light rectangles to SPI on a new weather or lamp animation frame.
		const uint32_t tick=now/350;
		air(tick);
		if(!full && tick!=lastAir){
			for(int i=0;i<ambient.count;i++){
				auto r=ambient.list[i];
				Ui::invalidate(r.x,r.y,r.r-r.x,r.b-r.y);
			}
		}
		// Restore the full overlay next frame, but only send changed gestures.
		bedside(false,tick,!full);
		bedside(true,tick,!full);
		lastAir=tick;
		actors(now);
		if(!full){
			for(int i=0;i<prior.count;++i){
				auto r=prior.list[i];dirty.add(r.x,r.y,r.r-r.x,r.b-r.y);
			}
			dirty.submit();
		}
		lastFrame=now;
	}
}

void leave(){active=false;prior.count=0;}

void draw(const State &s){
	using namespace Pet;
	const uint32_t now=millis();
	const bool first=!active;
	const bool header=first || s.hour!=current.hour || s.status!=current.status || s.temp!=current.temp ||
		s.weatherKind!=current.weatherKind || s.weatherValid!=current.weatherValid ||
		s.peerTemp!=current.peerTemp || s.peerWeather!=current.peerWeather;
	const bool floor=first || s.hour!=current.hour || s.weatherKind!=current.weatherKind || s.menu!=current.menu || s.choice!=current.choice || s.trip!=current.trip;
	const bool rebuild=first || s.hour!=current.hour || s.weatherKind!=current.weatherKind ||
		s.daysTogether!=current.daysTogether || s.sideB!=current.sideB ||
		s.a!=current.a || s.b!=current.b || s.status!=current.status;
	const bool stats=s.hunger!=current.hunger || s.mood!=current.mood || s.love!=current.love;
	const bool restart=first || s.pose!=current.pose || s.started!=current.started || s.menu!=current.menu;
	const bool motion=restart || s.touch.last!=current.touch.last ||
		s.touch.toy!=current.touch.toy || s.touch.strokes!=current.touch.strokes ||
		s.bubble!=current.bubble;
	current=s;
	if(first){
		active=true;
		if(!base){
			base=static_cast<uint8_t *>(ps_calloc(320*(bottom-top),2));
#if TV_DIAGNOSTICS && defined(ARDUINO_ARCH_ESP32)
			TV_LOG("[MEM] homeCache=%u psram=%u internal=%u\n",
				base?320u*(bottom-top)*2:0u,ESP.getFreePsram(),ESP.getFreeHeap());
#endif
		}
		cat.seed^=now;
	}
	if(restart || (rebuild && !cat.travelling() && !cat.pursuit())){
		Pose next=s.pose;
		if(next==Idle && s.menu==Browse && !s.started){
			const bool awake=!Schedule::night(s.hour) && !s.thunder && s.energy>=22 && s.idleMs<7200000;
			next=first && !greeted && awake?Run:choose(s,cat.random());
			if(first && awake)greeted=true;
		}
		if(next==Together)cat.x=160;
		cat.start(next,now,s);
	}
	if(header){paper(0,top);drawTopBar();if(!first)Ui::invalidate(0,0,320,top);}
	if(floor){footer();if(!first)Ui::invalidate(0,bottom,320,240-bottom);}
	if(rebuild){
		room();frame(now,true);
		if(first)Ui::invalidate();else Ui::invalidate(0,top,320,bottom-top);
	}else{
		if(stats){
			const auto *bg=bgPtr(background());
			if(bg) image(bg+2*(32*320+6),6,32,108,60,320);
			else box(6,32,108,60,0,0x162238);
			drawStatusCard();
			if(base)for(int y=32;y<92;y++)copyRegion(base+2*((y-top)*320+6),6,y,108,1);
			Ui::invalidate(6,32,108,60);
		}
		if(motion || stats)frame(now,false);
	}
}

void animate(uint32_t ms){
	if(!active || Ui::sliding() || (cat.preparing(ms) && current.menu==Pet::Browse))return;
	const bool moving=cat.travelling() || cat.pursuit() || current.menu==Pet::Wand ||
		(current.pose==Pet::Pounce && ms-cat.since<700);
	const uint32_t period=moving?40:current.menu==Pet::Stroke?60:145;
	if(ms-lastFrame>=period)frame(ms,false);
}
}
