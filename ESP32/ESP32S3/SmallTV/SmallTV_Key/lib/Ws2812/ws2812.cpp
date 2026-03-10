#include "ws2812.h"

CRGB leds[NUM_LEDS];

void MyWS2812::init(void)
{
	FastLED.addLeds<NEOPIXEL, WS2812_PIN>(leds, NUM_LEDS);
	FastLED.setBrightness(255);
}

void MyWS2812::update(void)
{
	leds[0] = CRGB::Red;
	FastLED.show();
	delay(500);

	leds[0] = CRGB::Black;
	FastLED.show();
	delay(500);
}
