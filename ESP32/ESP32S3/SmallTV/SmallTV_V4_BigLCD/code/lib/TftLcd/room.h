#pragma once

#include <TFT_eSPI.h>

namespace Room
{
	void begin();
	void update();
	int brightness();
	String temperatureText();
	String humidityText();
	bool draw(TFT_eSPI &display, uint16_t paper, uint16_t ink, uint16_t accent, bool force);
}
