#include "myConfig.h"
#include "myRotary.h"
#include "myWs2812.h"
#include "myTftLcd.h"
#include "myWifi.h"
#include "myWeb.h"

void setup()
{
	Serial.begin(SerialBaudConfig);

	myRotaryClass.init(BMA_PIN, BMB_PIN);
#if WS2812_ON
	myWs2812Class.init();
#endif
	// 	myConfigClass.init();

	// 	myLcdClass.init();
	// 	myWifiClass.init();
	// 	myLcdClass.setupWifiShow();

	// 	delay(1000);
	// #if WS2812_ON
	// 	myWs2812Class.showColor(WS2812_COLOR_BLACK);
	// #endif
}

void loop()
{
	/*
	// uint32_t m_time1 = millis();

	// ESP 复位
	myConfigClass.setEspRes();
	// 屏幕背光控制
	myLcdClass.screenBackLight();
	// 屏幕显示时钟数据
	myLcdClass.showClockData();
	// 更新城市数据
	myWebClass.updateCityMsg();
	// 屏幕滚动文本
	myLcdClass.showBannerData();
	// 按键滚动文本
	myLcdClass.buttonScrollBanner();
	// 屏幕显示GIF
	myLcdClass.showGif();
	// 屏幕显示温湿度数据
	myLcdClass.showWeatherWarning();
	// 断网重连
	myWifiClass.wifiReconnection();

	// uint32_t m_time2 = millis();

	// Serial.println("RunTimed:" + String(m_time2 - m_time1) + "ms");
	*/
}
