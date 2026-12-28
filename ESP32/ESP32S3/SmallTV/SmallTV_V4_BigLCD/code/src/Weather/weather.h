#pragma once
#include <Arduino.h>

struct WeatherData
{
	String place, sky, air, warning;
	int8_t outside = 0;
	String details[13];
};

struct WeatherBrief
{
	uint8_t kind = 0; // 0=unknown, 1=sunny, 2=cloudy, 3=rain, 4=snow
	int8_t temp = 0;
	bool valid = false;
	char sky[16]{};
};

namespace Weather
{
	void begin();
	void update(bool clockVisible);
	const WeatherBrief &brief();
}
