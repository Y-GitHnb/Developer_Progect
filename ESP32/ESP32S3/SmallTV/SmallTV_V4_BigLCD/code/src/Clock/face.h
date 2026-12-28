#pragma once
#include "menu.h"
namespace Face
{
	void paper(Desk::Theme t);
	void weather(Desk::Theme t,const char *city,const char *sky,const char *air);
	void clock(Desk::Theme t,int hour,int minute,const char *date,const char *weekday);
	void sensors(Desk::Theme t,const char *c,const char *rh);
	int bannerWidth(Desk::Theme t);
	void banner(Desk::Theme t,const char *s,bool warning,int alpha=255);
	void pose(Desk::Theme t,int frame);
	void separator(Desk::Theme t,int brightness);
	void nightPaper();
	void nightClock(int hour,int minute,const char *date,const char *weekday);
	void nightSeparator(int brightness);
	void nightSensors(const char *c,const char *rh);
	uint32_t themeAccent(Desk::Theme t);
	void menuPage(int index,int seconds);
	void wifi(int state,const char *ssid="",int progress=0);
}
