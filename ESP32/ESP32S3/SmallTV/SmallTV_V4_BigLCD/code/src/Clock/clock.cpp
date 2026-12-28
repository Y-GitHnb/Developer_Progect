#include "Display/myTftLcd.h"
#include "Display/paint.h"
#include "Sensors/room.h"
#include "Weather/weather.h"
#include "face.h"
#include "rain.h"
#include "device.h"
#include <TimeLib.h>
#include <utility>

namespace
{
	using namespace Desk;
	String place, sky, air, warning, details[13], remainder, bannerLine;
	uint32_t minuteStamp, bannerAt, bannerFadeAt, bannerStepAt, frameAt;
	int detailIndex, frame, bannerPhase;
	bool warningTurn, bannerAlert;

	String takeLine(String &text,int width)
	{
		unsigned end=0;
		int used=0;
		while (end<text.length())
		{
			unsigned next=end+1;
			while(next<text.length() && (text[next]&0xc0)==0x80) ++next;
			// The packed body font has fixed per-glyph advances and no kerning.
			used+=Paint::glyphWidth(text.c_str()+end,next-end,Paint::Body);
			if(used>width && end) break;
			end=next;
		}
		String line=text.substring(0,end);
		text.remove(0,end);
		return line;
	}

	void nextBanner(Theme t,bool immediate)
	{
		if (!remainder.length())
		{
			bannerAlert=warning.length() && warningTurn;
			warningTurn=!bannerAlert;
			if (bannerAlert) remainder=warning;
			else for(int i=0;i<14;i++)
			{
				remainder=detailIndex==13?Room::lightText():details[detailIndex];
				detailIndex=(detailIndex+1)%14;
				remainder.trim();
				if(remainder.length() && remainder.indexOf("null")<0) break;
				remainder="";
			}
		}
		bannerLine=takeLine(remainder,Face::bannerWidth(t));
		bannerAt=millis();
		if (immediate)
		{
			bannerPhase=0;
			Face::banner(t,bannerLine.c_str(),bannerAlert,255);
		}
		else
		{
			bannerPhase=2;
			bannerFadeAt=bannerAt;
			bannerStepAt=0;
			Face::banner(t,bannerLine.c_str(),bannerAlert,0);
		}
	}

	void tickBanner(Theme t)
	{
		const uint32_t ms=millis();
		if (bannerPhase==0)
		{
			if (ms-bannerAt>=bannerMs)
			{
				bannerPhase=1;
				bannerFadeAt=ms;
				bannerStepAt=0;
			}
			return;
		}
		if (bannerStepAt && ms-bannerStepAt<25) return;
		bannerStepAt=ms;
		const uint32_t elapsed=ms-bannerFadeAt;
		if (bannerPhase==1)
		{
			if (elapsed>=150) nextBanner(t,false);
			else Face::banner(t,bannerLine.c_str(),bannerAlert,255-int(elapsed*255/150));
		}
		else
		{
			if (elapsed>=200)
			{
				bannerPhase=0;
				bannerAt=ms;
				Face::banner(t,bannerLine.c_str(),bannerAlert,255);
			}
			else Face::banner(t,bannerLine.c_str(),bannerAlert,int(elapsed*255/200));
		}
	}

	void weatherLabels(Theme t)
	{
		Face::weather(t,place.length()?place.c_str():"天气",sky.length()?sky.c_str():"--",air.c_str());
		detailIndex=0;
		warningTurn=true;
		remainder="";
		nextBanner(t,true);
	}

	void climateLabels(Theme t,bool night=false,bool force=false)
	{
		static String lastTemp,lastHum;
		String temp=Room::temperatureText(),hum=Room::humidityText();
		if (!force && lastTemp==temp && lastHum==hum) return;
		lastTemp=temp;
		lastHum=hum;
		if(night) Face::nightSensors(temp.c_str(),hum.c_str());
		else Face::sensors(t,temp.c_str(),hum.c_str());
	}
}

void MyTftLcd::drawWeatherFrame()
{
	Face::paper(theme);
	minuteStamp=UINT32_MAX;
	weatherLabels(theme);
	climateLabels(theme,false,true);
	showClockData();
	frame=0;
	frameAt=millis();
	showGif();
}

void MyTftLcd::drawNightFrame()
{
	Face::nightPaper();
	minuteStamp=UINT32_MAX;
	climateLabels(theme,true,true);
	showClockData();
}

void MyTftLcd::showWeatherData(WeatherData &data, bool visible)
{
	place=std::move(data.place);
	sky=std::move(data.sky);
	air=std::move(data.air);
	warning=std::move(data.warning);
	for(int i=0;i<13;i++)details[i]=std::move(data.details[i]);
	if(visible && !nightActive) weatherLabels(theme);
}

void MyTftLcd::showClockData()
{
	if(Room::takeChanged())climateLabels(theme,nightActive);
	const time_t stamp=now();
	const uint32_t minuteNow=stamp<1704067200?0:stamp/60;
	if(minuteStamp!=minuteNow)
	{
		minuteStamp=minuteNow;
		if (!minuteStamp)
		{
			if(nightActive) Face::nightClock(-1,0,"","");
			else Face::clock(theme,-1,0,"","");
		}
		else
		{
			static const char *const days[]={"周日","周一","周二","周三","周四","周五","周六"};
			String date=String(month(stamp))+"月"+day(stamp)+"日";
			if(nightActive) Face::nightClock(hour(stamp),minute(stamp),date.c_str(),days[weekday(stamp)-1]);
			else Face::clock(theme,hour(stamp),minute(stamp),date.c_str(),days[weekday(stamp)-1]);
		}
	}
	static uint32_t colonAt;
	if(minuteStamp && millis()-colonAt>=(nightActive ? nightColonMs : 95))
	{
		colonAt=millis();
		if(nightActive) Face::nightSeparator(95+Paint::pulse()/2);
		else Face::separator(theme,125+Paint::pulse()/2);
	}
	if(!nightActive) tickBanner(theme);
}

void MyTftLcd::showGif()
{
	if(theme==NetworkSetup || nightActive)return;
	const uint32_t ms=millis();
	if(int32_t(ms-frameAt)<0)return;
	const bool ambient=(theme==Pond || theme==Tide || theme==Bird);
	const uint32_t period=theme==Raccoon?Rain::interval(frame):ambient?70:100;
	frameAt=(ms-frameAt>=period?ms:frameAt)+period;
	Face::pose(theme,frame);
	frame=(frame+1)%(theme==Raccoon?Rain::frames:ambient?60:10);
}

void MyTftLcd::restoreWeather()
{
	if(nightActive) drawNightFrame();
	else drawWeatherFrame();
}
