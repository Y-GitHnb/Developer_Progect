#ifndef __MY_TFTLCD_H__
#define __MY_TFTLCD_H__

#include <Arduino.h>
struct WeatherData;

class MyTftLcd
{
public:
	byte g_load_num; // 初始加载进度

	MyTftLcd(byte load_num, uint16_t background_color = 0xFFFF);

	void init(void);
	void restoreWeather();
	const uint8_t *chineseFont() const;
	uint8_t manualBrightness = 150;
	void screenBackLight(void);

	void setupWifiShow(void);

	static bool outPut(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap);
	void loading(byte time, byte num);

	void displayConnectWifiFalse(void);
	void connectWifi(void);

	void showWeatherData(WeatherData &data);
	void showClockData(void);
	void showGif(void);

private:
	void drawWeatherFrame();
	uint16_t g_background_color; // 背景色

	uint16_t g_gif_mode; // GIF 图片

	String g_temp; // 温度
	String g_hum;  // 湿度
};
extern MyTftLcd myLcdClass;

#endif
