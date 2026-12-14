#include "myConfig.h"
#include "myRotary.h"
#include "myWs2812.h"
#include "myTftLcd.h"
#include "myWifi.h"
#include "myWeb.h"
#include "myLove.h"

// 更换电脑后创建密码路径: SmallTV_V3_Love\include\mqttSecrets.h

void setup()
{
	Serial.begin(SerialBaudConfig);
	myRotaryClass.init(BMA_PIN, BMB_PIN);

#if WS2812_ON
	myWs2812Class.init();
#endif

	myConfigClass.init();
	myLcdClass.init();
	myWifiClass.init();
	myLcdClass.setupWifiShow();
	MyLove::init();
	myWebClass.startWeather();
}

// 只有 loop 访问 TimeLib。系统 SNTP 在后台同步，读取时间不发网络请求。
static void syncClock()
{
	static time_t previous;
	const time_t utc = time(nullptr);
	if (utc >= 1704067200 && (!previous || utc < previous || utc - previous >= 60))
	{
		previous = utc;
		setTime(utc + g_time_zone * SECS_PER_HOUR);
	}
}

void loop()
{
	syncClock();
	myConfigClass.setEspRes();
	myLcdClass.screenBackLight();
	myWifiClass.wifiReconnection();

	if (!MyLove::update())
	{
		myLcdClass.showClockData();
		myWebClass.updateCityMsg();
		myLcdClass.showGif();
	}

	delay(2);
}