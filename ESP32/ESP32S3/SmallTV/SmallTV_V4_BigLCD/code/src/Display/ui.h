#pragma once
#include <stdint.h>
#include "device.h"

class TFT_eSprite;
extern TFT_eSprite canvas;

namespace Ui
{
	bool begin();
	bool sliding();
#if TV_DIAGNOSTICS || !defined(ARDUINO_ARCH_ESP32)
	struct Stats { uint32_t refreshes, pixels, longestMs; };
	Stats takeStats();
#endif
	void tick();
	void slide(int direction);
	void slide(int direction,uint32_t eventAt);
	void settle();
	void invalidate(int x=0, int y=0, int w=320, int h=240);
	void press(bool down);
}
