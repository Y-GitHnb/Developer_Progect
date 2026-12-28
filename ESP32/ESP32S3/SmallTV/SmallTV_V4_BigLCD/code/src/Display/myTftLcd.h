#pragma once
#include <Arduino.h>
#include "Clock/menu.h"

class TFT_eSPI;
extern TFT_eSPI tft;
struct WeatherData;

class MyTftLcd
{
public:
	void init();
	void setupWifiShow();
	void screenBackLight();
	// Zero selects the light sensor. Manual levels range from 1 to 5.
	void setBrightness(uint8_t level) { manualBrightness = level * 51; }
	Desk::Theme currentTheme() const { return theme; }
	void setTheme(Desk::Theme t, bool persist = true);
	bool isNightMode() const { return nightActive; }
	bool inNightWindow() const;
	void enterNightMode(bool redraw = true);
	void exitNightMode(bool redraw = true);

	void connectWifi();
	void restoreWeather();
	void showWeatherData(WeatherData &data, bool visible);
	void showClockData();
	void showGif();

private:
	void drawWeatherFrame();
	void drawNightFrame();
	Desk::Theme theme = Desk::defaultTheme;
	uint8_t manualBrightness = 0;
	bool nightActive = false;
};

extern MyTftLcd myLcdClass;
