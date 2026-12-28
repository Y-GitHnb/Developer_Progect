#include "face.h"
#include "rain.h"
#include "Display/paint.h"
#include "Display/ui.h"
#include <cstdio>
#include <cstring>

namespace Face
{
using namespace Paint;
using namespace Desk;
namespace
{
	struct Style {
		Font digits;
		int cx,cy,step;
		Color ink,minutes,accent,mark;
	};
	constexpr Style styles[]={
		{Lake,107,82,40,0x113649,0x24586c,0x285769,0xb14a34},
		{Moon,112,78,41,0xfffaf0,0xcae6fd,0xb1d1eb,0xf1ce98},
		{Ink,102,78,38,0x102f2c,0x225149,0x335b53,0xb54b36},
		{Orbit,109,82,40,0x132e50,0x325580,0x315776,0x936039},
		{Play,105,82,39,0x573323,0x784931,0x754935,0xb04d25}
	};
	static_assert(sizeof(styles)/sizeof(*styles)==modeCount-1,"Each theme needs a style");
	const Style &style(Theme t){return styles[t-1];}
	constexpr bool isDark(Theme t){return t==Tide;}
	constexpr int pixels=320*240;
	constexpr int astroX=218,astroY=91,side=70;
	void patch(Theme t,int x,int y,int w,int h)
	{
		Ui::invalidate(x,y,w,h);
		if(t!=Raccoon)
			return image(data.faces+2*((t-1)*pixels+y*320+x),x,y,w,h);
		uint16_t row[320];
		for(int j=0;j<h;++j){
			for(int i=0;i<w;i++)row[i]=__builtin_bswap16(Rain::paper(data.rain,(y+j)*320+x+i));
			image(reinterpret_cast<uint8_t *>(row),x,y+j,w,1);
		}
	}
	void weatherIcon(const char *sky,int x,int y,const Style &s)
	{
		if (!*sky || !strcmp(sky,"--")) {
			arc(x,y,8,0,360,2,s.accent,180);
			dot(x,y,3,s.mark);
			return;
		}
		bool rain=strstr(sky,"雨"),cloud=rain||strstr(sky,"云")||strstr(sky,"阴")||strstr(sky,"雪");
		auto sun=s.mark;
		if (!cloud || strstr(sky,"云")){
			int a=x-(cloud?3:0),b=y-(cloud?4:0);
			dot(a,b,cloud?5:6,sun);
			if (!cloud) for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)
				if(i||j)dot(a+i*(j?7:10),b+j*(i?7:10),1,sun);
		}
		if(cloud){
			int b=y+(rain?-3:2);
			dot(x+2,b-2,6,s.accent);box(x-9,b-3,19,8,4,s.accent);
			if(rain)for(int i=-1;i<=1;i++)line(x+i*6,b+7,x+i*6-2,b+11,2,s.accent);
		}
	}
	void smallIcon(int x,int y,bool water,Color ink)
	{
		if(water){
			line(x,y-7,x-4,y,2,ink);line(x,y-7,x+4,y,2,ink);
			arc(x,y+2,5,336,204,2,ink);
		}else{
			arc(x,y-5,3,180,360,2,ink);
			line(x-2,y-5,x-2,y+2,2,ink);line(x+2,y-5,x+2,y+2,2,ink);
			dot(x,y+4,4,ink);
		}
	}
}
void paper(Theme t){patch(t,0,0,320,240);}
void weather(Theme t,const char *city,const char *sky,const char *air)
{
	const auto &s=style(t);
	int x=t==Tide?26:18;
	patch(t,x-2,9,235,33);
	weatherIcon(sky,x+10,26,s);
	x+=30;
	fit(city,x,26,80,Body,s.ink);
	x+=width(city,Body)>80?80:width(city,Body);
	box(x+10,20,1,13,0,s.accent,110);
	x+=21;
	fit(sky,x,26,48,Body,s.accent);
	x+=width(sky,Body)>48?48:width(sky,Body);
	if (*air && strcmp(air,"--")){
		dot(x+13,26,3,!strcmp(air,"优") || !strcmp(air,"良") ? (isDark(t)?0x96dcba:0x388369) : s.mark);
		fit(air,x+21,26,32,Body,s.accent);
	}
}
void separator(Theme t,int brightness)
{
	const auto &s=style(t);
	patch(t,s.cx-5,s.cy-16,10,34);
	for(int j=-1;j<=1;j+=2)dot(s.cx,s.cy+11*j,isDark(t)?3:4,s.mark,brightness);
}
void clock(Theme t,int hour,int minute,const char *date,const char *weekday)
{
	const auto &s=style(t);
	const int y=s.cy;
	patch(t,s.cx-91,y-36,182,72);
	int dateY=y+51;
	patch(t,s.cx-90,dateY-12,180,25);
	if(hour<0) return text("正在校时",s.cx,y,Label,s.ink,Center,2);
	char numerals[8];
	snprintf(numerals,sizeof(numerals),"%02d%02d",hour,minute);
	for(int i=0;i<4;i++)
	{
		const int offset=(i%3==0?s.step:0)+s.step/2+9;
		char ch[]={numerals[i],0};
		text(ch,s.cx+(i<2?-offset:offset),y,s.digits,i<2?s.ink:s.minutes,Center);
	}
	separator(t,235);
	int x=isDark(t) ? s.cx-(width(date,Body,1)+width(weekday,Body,1)+26)/2 : 19;
	text(date,x,dateY,Body,s.ink,Left,1);
	x+=width(date,Body,1);
	dot(x+13,dateY,2,s.mark);
	text(weekday,x+26,dateY,Body,s.accent,Left,1);
}
void sensors(Theme t,const char *c,const char *rh)
{
	const auto &s=style(t);
	const int x=isDark(t)?23:18;
	const int y=s.cy+84;
	patch(t,x-2,y-14,182,29);
	smallIcon(x+6,y,false,s.accent);
	smallIcon(x+99,y,true,s.accent);
	char buf[24];
	snprintf(buf,sizeof(buf),"%s°C",c);
	fit(buf,x+17,y,72,Reading,s.ink);
	snprintf(buf,sizeof(buf),"%s%%",rh);
	fit(buf,x+110,y,72,Reading,s.ink);
}
int bannerWidth(Theme t)
{
	if (t == Pond) return 164;
	if (t == Tide) return 185;
	if (t == Raccoon) return 256;
	return 240;
}
void banner(Theme t,const char *s,bool alert,int alpha)
{
	const auto &a=style(t);
	int x=t==Tide?18:19;
	const int y=t==Tide?196:212;
	int w=bannerWidth(t);
	patch(t,x-6,y-12,w+30,25);
	if (alpha <= 0) return;
	if (alpha > 255) alpha = 255;
	if (t == Raccoon)
		box(x-5,y-11,w+26,22,10,0xf7eee2,(alpha*140)/255);
	Color ink=alert?(isDark(t)?0xffae90:0xa43926):a.accent;
	if(t==Tide)x=24;
	if (alert) star(x+5,y,5,ink,(alpha*240)/255);
	else {
		line(x,y-3,x+8,y-3,2,a.accent,alpha);
		line(x+3,y+1,x+11,y+1,2,a.accent,alpha);
		line(x,y+5,x+5,y+5,2,a.accent,alpha);
	}
	text(s,x+18,y,Body,ink,Left,0,alpha);
}

void pose(Theme t,int frame)
{
	if(t==Pond){
		// 荷塘右下水面微涟漪（不与文字区域重叠）
		patch(t,208,154,60,50);
		for(int k=0;k<2;++k){
			int p=(frame+k*30)%60;
			int r=5+p/3;
			int a=(60-p)*110/60;
			if(a>4) arc(238,179,r,0,360,1,style(t).accent,a);
		}
		return;
	}
	if(t==Tide){
		// 月夜右上星光柔和闪烁
		patch(t,258,18,54,68);
		static constexpr int sx[3]={272,298,282}, sy[3]={30,44,72}, sr[3]={4,3,3};
		for(int k=0;k<3;++k){
			int p=(frame+k*20)%60;
			int tri=p<30?p:60-p;
			int a=35+tri*6;
			star(sx[k],sy[k],sr[k],0xfff3cf,a);
		}
		return;
	}
	if(t==Bird){
		// 竹影右上轻缓飘叶
		patch(t,256,46,56,90);
		for(int k=0;k<2;++k){
			int p=(frame+k*30)%60;
			int lx=276+k*14+((p<30?p:60-p)-15)/2;
			int ly=52+(p*72)/60;
			int fade=p<10?p*18:(p>48?(60-p)*15:180);
			if(fade>8) line(lx,ly,lx+5,ly+3,2,style(t).accent,fade);
		}
		return;
	}
	if(t==Space){
		Ui::invalidate(astroX,astroY,side,side);
		return image(data.faces+2*(Space*pixels+frame*side*side),astroX,astroY,side,side,side);
	}
	if(t!=Raccoon)return;
	static const uint8_t *next;
	if(!frame)next=data.rain+Rain::animation;
	Rain::Region a(next);
	Rain::Decoder decoder(next+4);
	int x=Rain::x+a.left,y=Rain::y+a.top;
	Ui::invalidate(x,y,a.w,a.h);
	uint16_t row[Rain::width];
	for (int j=0;j<a.h;j++){
		for (int i=0;i<a.w;i++){
			uint8_t index=decoder.next();
			row[i]=__builtin_bswap16(index?Rain::color(data.rain,16+index):Rain::paper(data.rain,320*(y+j)+x+i));
		}
		image(reinterpret_cast<uint8_t *>(row),x,y+j,a.w,1);
	}
	next=decoder.cursor;
}
void nightPaper()
{
	box(0,0,320,240,0,0x000000);
	box(76,166,168,1,0,0x1f2630);
	Ui::invalidate();
}
void nightSeparator(int brightness)
{
	box(150,92,20,44,0,0x000000);
	Ui::invalidate(150,92,20,44);
	for(int j=-1;j<=1;j+=2){
		dot(160,114+14*j,6,0xd99b4e,brightness/4);
		dot(160,114+14*j,4,0xd99b4e,brightness);
	}
}
void nightClock(int hour,int minute,const char *date,const char *weekday)
{
	box(40,42,240,28,0,0x000000);
	Ui::invalidate(40,42,240,28);
	box(24,74,272,80,0,0x000000);
	Ui::invalidate(24,74,272,80);
	if(hour<0) return text("正在校时",160,114,Label,0xe6d8c3,Center,2);
	const int dw=width(date,Body,1)+width(weekday,Body,1)+22;
	int x=160-dw/2;
	text(date,x,56,Body,0x6e7b8b,Left,1);
	x+=width(date,Body,1);
	dot(x+11,56,2,0xd99b4e);
	text(weekday,x+22,56,Body,0x6e7b8b,Left,1);
	char numerals[8];
	snprintf(numerals,sizeof(numerals),"%02d%02d",hour,minute);
	constexpr int step=44;
	for(int i=0;i<4;i++){
		const int offset=(i%3==0?step:0)+step/2+12;
		char ch[]={numerals[i],0};
		text(ch,160+(i<2?-offset:offset),114,Moon,i<2?0xe6d8c3:0xb9a88f,Center);
	}
	nightSeparator(230);
}
void nightSensors(const char *c,const char *rh)
{
	box(40,174,240,32,0,0x000000);
	Ui::invalidate(40,174,240,32);
	char tBuf[24],hBuf[24];
	snprintf(tBuf,sizeof(tBuf),"%s°C",c);
	snprintf(hBuf,sizeof(hBuf),"%s%%",rh);
	const int tw=width(tBuf,Body), hw=width(hBuf,Body);
	int x=160-(16+tw+26+16+hw)/2;
	smallIcon(x+5,190,false,0x6e7b8b);
	text(tBuf,x+16,190,Body,0x758394,Left);
	x+=16+tw+26;
	smallIcon(x+5,190,true,0x6e7b8b);
	text(hBuf,x+16,190,Body,0x758394,Left);
}
uint32_t themeAccent(Theme t)
{
	return style(t==NetworkSetup?Tide:t).mark;
}
void menuPage(int index,int seconds)
{
	const auto &entry=menu[index];
	Theme t=entry.theme;
	if (t==NetworkSetup)image(data.scenes+4*2*pixels);
	else {paper(t);pose(t,0);}
	const Style &s=style(t==NetworkSetup?Tide:t);
	char label[28];
	snprintf(label,sizeof(label),"MODE  %02d   /   %02d",index+1,modeCount);
	text(label,20,30,Small,s.accent,Left,1);
	text(entry.name,18,93,Head,s.ink,Left,3);
	box(20,122,26,3,2,s.mark);
	text("旋转选择",20,151,Body,s.accent,Left,1);
	box(0,192,320,48,0,0x0b1c30,214);
	text("按下确认",20,215,Body,0xffffff);
	if(seconds>0){
		snprintf(label,sizeof(label),"%ds",seconds);
		text(label,103,215,Small,0xffe0ac);
	}
	pager(300,215,index,modeCount,0xffffff,0xffdb9f);
	Ui::invalidate();
}
void wifi(int state,const char *ssid,int progress)
{
	if(state!=0 || progress==0){
		image(data.scenes+4*2*pixels);
		fade(0,240,0x07152a,180,0,true,212);
		text("WI-FI",20,30,Small,0xffcb9e,Left,2);
		text(state==0?"正在连接":state==1?"手机配网":"连接失败",18,80,Head,0xfff7eb);
		if(state==0) fit(ssid,20,130,116,Body,0xd4eaff);
		else {
			text(state==1?"连接热点":"检查网络",20,123,Body,0xc1dbf7);
			text(state==1?"桌面小电视":"重新配网",20,151,Label,0xffdfb2);
			text("192.168.4.1",20,210,Reading,0xfff5de);
		}
		Ui::invalidate();
	}
	if(state==0){
		box(20,210,280,5,3,0x38506a);
		box(20,210,280*progress/194,5,3,0xffdaa3);
		Ui::invalidate(20,210,280,5);
	}
}
}
