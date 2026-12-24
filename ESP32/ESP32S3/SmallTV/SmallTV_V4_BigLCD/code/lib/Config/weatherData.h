#pragma once
#include <Arduino.h>

struct WeatherData
{
	String place, sky, temp, hum, air, warning;
	String details[13];
};
