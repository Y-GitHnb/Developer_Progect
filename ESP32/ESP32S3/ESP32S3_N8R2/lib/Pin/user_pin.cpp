#include "user_pin.h"

CRGB leds[NUM_LEDS]; // 一个 WS2812 灯珠

/**
 * 初始化引脚
 */
void user_pinInit(void)
{
	// pinMode(SYS_LED, OUTPUT);

	FastLED.addLeds<NEOPIXEL, SYS_LED>(leds, NUM_LEDS);
	FastLED.setBrightness(50); // 亮度范围 0-255
	showColor(WS2812_COLOR_YELLOW);

	pinMode(KEY_SELECT, INPUT_PULLUP);
	pinMode(KEY_CONFIRM, INPUT_PULLUP);
}

/**
 * 显示颜色
 * @param color: 要显示的颜色
 */
void showColor(WS2812_COLOR color)
{
	leds[0] = color;
	FastLED.show();
	delay(10);
}
