#include "panel.h"
#include "Clock/face.h"
#include "Display/paint.h"
#include "Display/ui.h"
#include <lvgl.h>
#include <cstdio>
#include <Arduino.h>

namespace Cards
{
using namespace Paint;
namespace
{
	constexpr Color ivory=0xfff8ea,soft=0xc1d3e7,deep=0x091627;
	constexpr Color shades[]={0xff91b2,0x76dcff,0xffce7c};
	constexpr Color accents[]={0,0x3be0ff,0xffbf87,0xffcc5c,0xffb3aa,0x85e5d8,0xffcda6,0xffda98,0x9ad4ff};
	constexpr const char *headings[]={"","WORKDAY","PAIRING","COZY HOME","POSTCARD","PLAY","TOGETHER","BRIGHTNESS","WATCH FACE"};
	static_assert(sizeof(accents)/sizeof(Color)==PageCount,"Page palette");
	static_assert(sizeof(headings)/sizeof(*headings)==PageCount,"Page headings");
	const uint8_t *lampScene(){return data.scenes+320*240*2*2;}
	const uint8_t *scene(Page page)
	{
		if(page==Game) return data.gameBg;
		int idx=0;
		switch(page)
		{
		case Days: idx=0; break;
		case Mail: idx=1; break;
		case Link: idx=4; break;
		case Light: idx=5; break;
		default: idx=0; break;
		}
		return data.scenes+320*240*2*idx;
	}
	Page active=Clock;
	int meter=0, painted=-1, target=-1;

	Match game=Lobby;
	uint32_t lastFrame;
	int connection, chosen, badge=-1, lift=100, drawnLift=100;
	bool responding, diceOnly, showingNotice, lampDecor;

	void liftStep(void *,int32_t v){lift=v;}
	void liftIn()
	{
		lv_anim_del(&lift,liftStep);
		lv_anim_t a;
		lv_anim_init(&a);
		lv_anim_set_var(&a,&lift);
		lv_anim_set_values(&a,0,100);
		lv_anim_set_exec_cb(&a,liftStep);
		lv_anim_set_time(&a,240);
		lv_anim_set_path_cb(&a,lv_anim_path_overshoot);
		if(!lv_anim_start(&a)) lift=100;
	}
	Color accent;

	// Snapshot the static labels and translucent cards before drawing the digits.
	// Reusing this patch avoids recompositing the background once a second.
	struct TimerPatch
	{
		static constexpr int x=15, w=142, y1=64, h1=46, y2=153, h2=30;
		uint8_t *pixels=nullptr;
		int slot=-1;

		void save(int index)
		{
			if (!pixels) pixels=static_cast<uint8_t *>(ps_calloc(w*(h1+h2),2));
			if (!pixels) return;
			copyRegion(pixels,x,y1,w,h1);
			copyRegion(pixels+2*w*h1,x,y2,w,h2);
			slot=index;
		}
		void restore()
		{
			image(pixels,x,y1,w,h1,w);
			image(pixels+2*w*h1,x,y2,w,h2,w);
			Ui::invalidate(x,y1,w,h1);
			Ui::invalidate(x,y2,w,h2);
		}
	} timerPatch;

	void timerValues(const View &v)
	{
		fit(v.value,21,84,130,Head,(v.offWork || (v.editing && v.editField>0)) ? accent : ivory);
		box(21,103,130,5,2,0x26384f,220);
		const int pct=v.percent<0 ? 0 : (v.percent>100 ? 100 : v.percent);
		const int fillW=130*pct/100;
		if(fillW>0) box(21,103,fillW<4 ? 4 : fillW,5,2,accent);
		fit(v.bottomValue,21,168,130,Label,ivory);
	}

	void meterStep(void *,int32_t v){meter=v;}
	void setMeter(int percent)
	{
		if (target==percent) return;
		lv_anim_del(&meter,meterStep);
		if (target<0) meter=0;
		target=percent;
		lv_anim_t a;
		lv_anim_init(&a);
		lv_anim_set_var(&a,&meter);
		lv_anim_set_values(&a,meter,target);
		lv_anim_set_exec_cb(&a,meterStep);
		lv_anim_set_time(&a,180);
		lv_anim_set_path_cb(&a,lv_anim_path_ease_out);
		if(!lv_anim_start(&a)) meter=target;
	}
	void drawMeter()
	{
		// Restore the rounded ends before drawing the new fill.
		image(scene(Light)+2*(183*320+20),20,183,280,8);
		box(20,183,280,8,4,0x3b5369);
		box(20,183,280*meter/100,8,4,accent);
		for(int i=1;i<5;i++)box(18+i*56,183,3,8,0,0x1a2e45);
		painted=meter;
		Ui::invalidate(20,183,280,8);
	}

	void footer(const View &v)
	{
		if(active==Light) fade(193,47,0x061322,0,234);
		else {
			fade(183,57,0x061322,0,234);
			box(20,193,280,1,0,ivory,65);
		}
		if (active==Game && v.match==Waiting) arc(27,215,6,300,225,2,accent);
		else {
			dot(27,215,7,accent,72);
			dot(27,215,4,accent);
		}
		fit(v.hint,44,215,152,Body,ivory);
		if(!v.popup) pager(300,215,v.page,PageCount,ivory,accent);
	}
	void status(int x,int y,int state)
	{
		Color ink=state==2?0x75edbf:state==1?0xffcd74:0xa3aec0;
		dot(x,y,7,ink,50);
		dot(x,y,4,ink);
	}
	void eyebrow(const char *s)
	{
		box(20,25,15,2,1,accent);
		text(s,43,26,Small,accent,Left,2);
	}
	void die(int x,int y,int size,int n)
	{
		int r=size/5, off=size/4, pip=size/13;
		box(x-size/2,y-size/2+4,size,size,r,0xb67855);
		box(x-size/2,y-size/2,size,size,r,0xf7d7aa);
		box(x-size/2+2,y-size/2+1,size-4,size-5,r-1,0xfff1d5);
		auto mark=[&](int u,int v){dot(x+u,y+v-2,pip,n==1?0xd95453:0x293857);};
		if(n&1) mark(0,0);
		if(n>=2){mark(-off,-off);mark(off,off);}
		if(n>=4){mark(-off,off);mark(off,-off);}
		if(n==6){mark(-off,0);mark(off,0);}
	}
	void pedestal(int cx,Color rim)
	{
		dot(cx,97,38,rim,24);
		box(cx-42,135,84,10,5,0x0c1930,224);
		box(cx-38,134,76,3,1,rim,215);
	}
	void vsBadge()
	{
		box(137,80,46,36,12,0x0a1428,225);
		box(142,80,18,2,1,0x3be0ff,220);
		box(160,80,18,2,1,0xff6b8b,220);
		box(142,114,18,2,1,0x3be0ff,180);
		box(160,114,18,2,1,0xff6b8b,180);
		text("VS",160,98,Label,ivory,Center,1);
	}
	void hand(int x,int move,bool dice,Color rim)
	{
		pedestal(x,rim);
		if(move<0){
			dot(x,95,31,0x0b1c36,210);
			arc(x,95,31,0,360,2,rim,155);
			text("?",x,95,Large,soft,Center);
		}
		else if(dice)die(x,94,52,move);
		else symbol(move,x,93,78);
	}
	void hubIcon(int index, int cx, int cy)
	{
		if (index == 0)
		{
			// Dual-player VS emblem
			box(cx - 24, cy - 17, 48, 34, 10, 0x0a1428, 225);
			box(cx - 19, cy - 17, 19, 2, 1, 0x3be0ff, 220);
			box(cx, cy - 17, 19, 2, 1, 0xff6b8b, 220);
			box(cx - 19, cy + 15, 19, 2, 1, 0x3be0ff, 180);
			box(cx, cy + 15, 19, 2, 1, 0xff6b8b, 180);
			dot(cx - 26, cy - 12, 3, 0x3be0ff, 180);
			dot(cx + 26, cy + 12, 3, 0xff6b8b, 180);
			text("VS", cx, cy, Label, ivory, Center, 1);
		}
		else if (index == 1)
		{
			// Mini Breakout bricks + ball + paddle
			constexpr Color rowC[3] = {0xff6b8b, 0x3be0ff, 0xffd166};
			for (int r = 0; r < 3; ++r)
				for (int c = 0; c < 4; ++c)
				{
					if (r == 2 && c == 2) continue;
					box(cx - 26 + c * 14, cy - 19 + r * 8, 11, 5, 2, rowC[r]);
				}
			dot(cx + 6, cy + 7, 3, ivory);
			box(cx - 15, cy + 16, 30, 4, 2, 0x3be0ff);
		}
		else
		{
			// Mini Star Dodge spaceship + stars
			star(cx - 19, cy - 12, 5, 0xffd166, 235);
			dot(cx + 20, cy - 7, 4, 0xff6b8b, 210);
			dot(cx + 20, cy - 7, 2, 0x3b3152);
			box(cx - 2, cy + 11, 4, 7, 2, 0x3be0ff, 210);
			box(cx - 10, cy + 3, 20, 6, 2, 0x30507a);
			box(cx - 11, cy + 4, 3, 7, 1, 0x3be0ff);
			box(cx + 8, cy + 4, 3, 7, 1, 0x3be0ff);
			box(cx - 4, cy - 7, 8, 16, 4, ivory);
			box(cx - 2, cy - 11, 4, 6, 2, 0x3be0ff);
			box(cx - 2, cy - 4, 4, 5, 1, 0x102848);
		}
	}
	void hubCards(bool selecting)
	{
		constexpr const char *labels[3] = {"双人对战", "打砖块", "星际战机"};
		constexpr const char *subs[3] = {"双人", "单人", "单人"};
		image(scene(Game) + 2 * (46 * 320 + 10), 10, 46, 300, 138);
		const int sel = selecting ? constrain(chosen, 0, 2) : 0;
		for (int i = 0; i < 3; ++i)
		{
			const int x = 14 + i * 101;
			const bool hi = (i == sel);
			const int dy = (selecting && hi) ? -(lift * 4 / 100) : 0;
			const int y = 56 + dy;
			if (hi)
			{
				box(x - 2, y - 2, 94, 122, 13, 0x3be0ff, selecting ? 220 : 120);
				box(x, y, 90, 118, 11, 0x0b1628, 232);
				box(x + 25, y + 114, 40, 4, 2, 0x3be0ff, selecting ? 255 : 150);
			}
			else
			{
				box(x - 1, y - 1, 92, 120, 12, ivory, 35);
				box(x, y, 90, 118, 11, 0x0b1628, 175);
			}
			hubIcon(i, x + 45, y + 39);
			fit(labels[i], x + 45, y + 83, 82, Body, hi ? ivory : soft, Center);
			text(subs[i], x + 45, y + 101, Body, hi ? 0x3be0ff : soft, Center);
		}
		Ui::invalidate(10, 46, 300, 138);
	}
	void options()
	{
		const int first=responding && diceOnly ? 3 : 0;
		const int count=!responding ? 4 : diceOnly ? 1 : 3;
		image(scene(Game)+2*(46*320+16),16,46,288,102);
		for(int i=first;i<first+count;i++){
			int x=160+56*(i-first)-28*(count-1);
			bool selected=i==chosen;
			if(selected){
				box(x-27,56,54,82,14,0x3be0ff,155);
				box(x-25,58,50,78,12,0x0b1628,220);
				box(x-12,130,24,3,2,0x3be0ff);
			}
			else box(x-25,60,50,74,12,0x0b1628,150);
			int cy=selected?98-lift*6/100:93;
			if(i==3) die(x,cy,selected?34+lift/10:34,5);
			else symbol(i,x,cy,selected?50+lift*13/100:50,selected?255:165);
		}
		Ui::invalidate(16,46,288,102);
	}
	void play(const View &v)
	{
		box(0,0,160,2,0,0x3be0ff,235);
		box(160,0,160,2,0,0xff6b8b,235);
		if(v.popup)
		{
			text(v.title,160,45,Label,accent,Center);
			// A small hourglass for expired challenges.
			for(int s=-1;s<=1;s+=2){
				line(146,92+s*17,174,92+s*17,3,accent);
				line(150,92+s*14,170,92-s*14,2,soft);
			}
			line(154,82,166,82,3,ivory);
			line(155,103,165,103,3,ivory);
			fit(v.value,160,147,202,Head,ivory,Center);
			return;
		}
		box(0,2,320,38,0,0x091326,185);
		box(16,40,288,1,0,ivory,45);
		dot(24,22,4,0x3be0ff);
		text(v.title,36,22,Label,ivory);
		status(224,22,v.status);
		text(v.status==2?"对方在线":v.status==1?"等待对方":"未连接",300,22,Body,soft,Right);
		if(v.match==Lobby || v.match==Menu){
			hubCards(v.match==Menu);
			return;
		}
		if(v.match==Choosing) options();
		else{
			hand(84,v.mine,v.dice,0x3be0ff);
			hand(236,v.match==Reveal?v.theirs:-1,v.dice,0xff6b8b);
			vsBadge();
		}
		if(v.match==Reveal){
			box(24,154,272,26,13,0x0b1628,215);
			text(v.detail,78,167,Body,ivory,Center);
			text(v.value,160,167,Label,v.result<0?0xff6b8b:0x3be0ff,Center);
			text(v.peerValue,242,167,Body,ivory,Center);
		}
		else{
			box(84,154,76,26,13,0x3be0ff,155);
			box(160,154,76,26,13,0xff6b8b,155);
			box(86,156,148,22,11,0x0b1628,232);
			fit(v.value,160,167,138,Body,ivory,Center);
		}
	}
	// Tint highlights while retaining the painted glass and its reflections.
	void glass(int tone)
	{
		if(tone==2)return;
		const uint8_t *base=lampScene();
		uint16_t row[174];
		for(int y=42;y<193;y++){
			auto *p=base+2*(y*320+146);
			for(int j=0;j<174;j++,p+=2){
				lv_color_t c;
				c.full=uint16_t(p[0])|(uint16_t(p[1])<<8);
				int r=LV_COLOR_GET_R(c),b=LV_COLOR_GET_B(c);
				if(r>b && r>8){
					int g=LV_COLOR_GET_G(c);
					if(tone==1) c=lv_color_make(b*7,g*3+r*2,r*8);
					else c=lv_color_make(r*8,g*3,b*6+r*2);
				}
				row[j]=c.full;
			}
			image(reinterpret_cast<uint8_t *>(row),146,y,174,1);
		}
	}
	void decor()
	{
		const int a=pulse();
		if(active==Game || active==Clock || active==Light || active==Dial || active==Countdown || active==Home)return;
		if(active==Days){
			image(scene(Days)+2*(8*320+131),131,8,36,36);
			symbol(3,149,26,25+a/42);
			Ui::invalidate(131,8,36,36);
		}
		if(active==Link){
			const int x=232,y=71;
			image(scene(Link)+2*(40*320+206),206,40,52,33);
			if(connection){
				for(int i=0;i<3;i++){
					int wave=connection==2 ? (lv_tick_get()/240)%3 : -1;
					arc(x,y,9+i*7,232,308,2,accent,i==wave?255:95);
				}
				dot(x,y,2,accent);
			}
			Ui::invalidate(206,40,52,33);
			return;
		}
		int x=active==Days?201:active==Mail?(lampDecor?239:212):252;
		int y=active==Days?24:active==Mail?(lampDecor?30:46):61;
		const uint8_t *bg=(active==Mail && lampDecor)?lampScene():scene(active);
		image(bg+2*((y-11)*320+x-11),x-11,y-11,22,22);
		star(x,y,3+a/51,ivory,64+3*a/4);
		Ui::invalidate(x-11,y-11,22,22);
	}
}

void leave()
{
	timerPatch.slot=-1;
	if(target>=0) lv_anim_del(&meter,meterStep);
	lv_anim_del(&lift,liftStep);
	target=-1;
	badge=-1;
	game=Lobby;
	active=Clock;
}

void draw(const View &v)
{
	if(v.page==Clock || v.page>=PageCount)return;
	if(v.page!=active || v.popup!=showingNotice)leave();
	active=v.page;
	showingNotice=v.popup;
	const bool popup=v.popup;
	const bool mailLamp=(active==Mail && v.choice>=7 && v.choice<10);
	const int lamp=mailLamp?(v.choice-7):0;
	lampDecor=mailLamp;
	connection=v.status;
	responding=v.theirs>=0;
	diceOnly=v.dice;
	if ((active==Mail && v.sticker>=0 && v.sticker!=badge) ||
		(active==Game && (v.match==Choosing || v.match==Menu) && (game!=v.match || chosen!=v.choice))) liftIn();
	game=v.match;
	chosen=v.choice;
	badge=v.sticker;
	drawnLift=lift;
	accent=mailLamp?shades[lamp]:accents[active];
	if(active==Dial){
		const int idx=(v.choice>=0 && v.choice<Desk::clockThemeCount)?v.choice:0;
		const Desk::Theme preview=Desk::menu[idx].theme;
		accent=Face::themeAccent(preview);
		Face::paper(preview);
		Face::pose(preview,0);
		box(14,14,160,96,14,deep,196);
		box(24,26,15,2,1,accent);
		text(headings[Dial],47,27,Small,accent,Left,2);
		fit(v.value,24,62,140,Head,ivory);
		text(v.detail,24,92,Body,soft);
	}
	else if(active==Countdown){
		const int slot=(v.avatarFemale ? 2 : 0) + (v.offWork ? 1 : 0);
		accent = v.offWork ? 0xffc65c : 0x3be0ff;
		if(v.timerTick && !v.editing && !popup && timerPatch.slot==slot){
			timerPatch.restore();
			timerValues(v);
			return;
		}
		image(data.countdown + 320 * 240 * 2 * slot);
		box(0,0,320,2,0,accent,235);
		dot(20,22,4,accent);
		text(v.offWork ? "FREE TIME" : "WORKDAY",31,22,Small,accent,Left,1);
		const bool hiTop = v.editing && v.editField > 0;
		box(11,43,150,80,11,hiTop ? accent : ivory,hiTop ? 195 : 40);
		box(12,44,148,78,10,0x0b1628,hiTop ? 228 : 208);
		fit(v.topLabel,21,58,130,Body,hiTop ? accent : soft);
		text(v.startText,21,114,Small,soft,Left,0,190);
		text(v.endText,151,114,Small,soft,Right,0,190);
		box(11,129,150,56,11,ivory,40);
		box(12,130,148,54,10,0x0b1628,208);
		fit(v.bottomLabel,21,145,130,Body,soft);
		timerPatch.slot=-1;
		if(!v.editing && !popup)timerPatch.save(slot);
		timerValues(v);
	}
	else{
		image(mailLamp?lampScene():scene(active));
		if(v.themeAccent) box(0,0,320,2,0,v.themeAccent,185);
		if(active==Game) play(v);
		else {
			if(active==Light && !popup)
				box(0,0,320,183,0,deep,(100-v.percent)*14/10);
		eyebrow(mailLamp ? "MOOD LIGHT" : (popup && active==Mail ? "MESSAGE" : headings[active]));
		text(mailLamp && !popup ? "互动灯光" : v.title,18,62,Label,ivory);
		if(popup && (active==Link || active==Light))
		{
			fit(v.value,18,116,active==Link?139:151,Head,accent);
		}
		else switch(active){
		case Days:{
			const Font size=v.detail[0] && width(v.value,Serif)<=98 ? Serif : Label;
			fit(v.value,16,110,113,size,accent);
			if(v.detail[0]) {
				int dx=width(v.value,size);
				text("天",19+dx,116,Body,ivory);
				text(v.detail,17,159,Body,ivory);
			}
			break;
		}
		case Mail:
			if(mailLamp){
				glass(lamp);
				fit(v.value,18,113,150,Head,accent);
				if(popup)break;
				for(int i=0;i<3;i++){
					int x=32+i*37;
					dot(x,159,9,shades[i]);
					if(lamp==i)arc(x,159,14,0,360,2,ivory);
				}
				break;
			}
			fit(v.value,18,115,151,Head,ivory);
			if(badge>=0) symbol(badge,243,122,60+lift*29/100);
			if(!popup){
				if(v.editing) pager(108,161,v.choice,7,ivory,accent);
				else {
					status(26,161,v.status);
					text(v.detail,40,161,Body,soft);
				}
			}
			break;
		case Link:
			box(19,92,111,46,15,0x26384f);
			for(int i=0;i<2;i++){
				int x=48+i*53;
				if(v.choice==i)box(x-26,95,52,40,12,accent);
				text(i?"B":"A",x,115,Label,i==v.choice?deep:soft,Center);
			}
			status(26,162,v.status);
			fit(v.detail,40,162,111,Body,soft);
			break;
		case Light:
			text(v.value,16,111,Large,ivory);
			text(v.detail,19,150,Body,accent);
			setMeter(v.percent);
			drawMeter();
			break;
		default: break;
		}
		}
	}
	footer(v);
	decor();
	lastFrame=lv_tick_get();
	Ui::invalidate();
}

void animate(uint32_t ms)
{
	if(active==Light && !showingNotice && meter!=painted)drawMeter();
	if(drawnLift!=lift)
	{
		drawnLift=lift;
		if(active==Game && game==Choosing) options();
		else if(active==Game && game==Menu) hubCards(true);
		if(active==Mail && badge>=0){
			image(scene(Mail)+2*(70*320+191),191,70,104,104);
			symbol(badge,243,122,60+lift*29/100);
			Ui::invalidate(191,70,104,104);
		}
	}
	if(active==Clock || ms-lastFrame<90)return;
	decor();
	lastFrame=ms;
}
}
