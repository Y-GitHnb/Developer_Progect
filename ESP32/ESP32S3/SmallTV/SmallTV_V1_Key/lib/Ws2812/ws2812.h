#ifndef __WS2812_H__
#define __WS2812_H__

#include <FastLED.h>

#include "myConfig.h"

#define NUM_LEDS 1

class MyWS2812
{
public:
	void init(void);
	void update(void);

private:
};

#endif
