#pragma once
#include "device.h"
#include <stdint.h>

namespace Board
{
	void begin();
	void beep();
	void showColor(uint32_t rgb);
}
