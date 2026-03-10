#include "myConfig.h"
#include "myTftLcd.h"
#include "myWifi.h"
#include "myWeb.h"
#include "myRotary.h"

#include "img.h"

void setup()
{
	Serial.begin(SerialBaudConfig);

	myRotaryClass.init(BMA_PIN, BMB_PIN);

	// myConfigClass.init();
	// myLcdClass.init();
	// myWifiClass.init();
	// myLcdClass.setupWifiShow();

	myConfigClass.init();
	myLcdClass.init();
	myLcdClass.showClockTestData("测试图片");
	delay(2000);
	myLcdClass.showClockTestJpg(start_end, sizeof(start_end));
}

void loop()
{
	delay(1000);
}
