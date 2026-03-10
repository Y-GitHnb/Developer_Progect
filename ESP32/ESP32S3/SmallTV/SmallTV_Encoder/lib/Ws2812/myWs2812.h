#ifndef __MYWS2812_H__
#define __MYWS2812_H__

#include <FastLED.h>

#include "myConfig.h"

#define NUM_LEDS 1

typedef enum
{
	WS2812_COLOR_BLACK = CRGB::HTMLColorCode::Black,
	WS2812_COLOR_AQUA = CRGB::HTMLColorCode::Aqua,
	WS2812_COLOR_RED = CRGB::HTMLColorCode::Red,
	WS2812_COLOR_GREEN = CRGB::HTMLColorCode::Green,
	WS2812_COLOR_BLUE = CRGB::HTMLColorCode::Blue,
	WS2812_COLOR_YELLOW = CRGB::HTMLColorCode::Yellow,
	WS2812_COLOR_PURPLE = CRGB::HTMLColorCode::Purple,
	WS2812_COLOR_CYAN = CRGB::HTMLColorCode::Cyan,
	WS2812_COLOR_WHITE = CRGB::HTMLColorCode::White,
} WS2812_COLOR;

class MyWS2812
{
public:
	void init(void);
	void showColor(WS2812_COLOR color);
	void pollColor(void);

private:
};
extern MyWS2812 myWs2812Class;

#endif
