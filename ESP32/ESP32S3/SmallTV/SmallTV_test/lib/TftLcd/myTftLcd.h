#ifndef __MY_TFTLCD_H__
#define __MY_TFTLCD_H__

#include <pgmspace.h>

#include <SPI.h>
#include <TFT_eSPI.h>
#include <ArduinoJson.h>

#include "myConfig.h"
#include "myWifi.h"
#include "myRotary.h"

class MyTftLcd
{
public:
	byte g_load_num; // 初始加载进度

	MyTftLcd(byte load_num, uint16_t background_color = 0xFFFF);

	void init(void);
	int backLightFilter(void);
	void screenBackLight(void);

	void setupWifiShow(void);

	static bool outPut(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap);
	void loading(byte time, byte num);

	void displayConnectWifiFalse(void);
	void connectWifi(void);

	void scrollTxt(int pos);
	void buttonScrollTxt(int pos);

	void showWeaterData(String *cityDZ, String *dataSK, String *dataFC, String *dataSuggest, String *dataWarn);
	void showClockData(void);
	void showBannerData(void);
	void showWeatherWarning(void);
	void buttonScrollBanner(void);
	void showGif(void);
	void showClockTestData(const char *string);
	void showClockTestJpg(const uint8_t *array, uint32_t array_size);

private:
	uint16_t g_background_color; // 背景色

	uint16_t g_gif_mode; // GIF 图片

	String g_temp; // 温度
	String g_hum;  // 湿度

	String g_scroll_text[6];		// 滚动显示的文本
	int g_scroll_text_index;		// 滚动显示的文本索引
	String g_button_scroll_text[8]; // 按键滚动文字
	int g_button_scroll_text_index; // 按键滚动文字索引

protected:
};
extern MyTftLcd myLcdClass;

#endif
