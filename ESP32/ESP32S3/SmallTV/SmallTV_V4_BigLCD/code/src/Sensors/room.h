#pragma once

#include <Arduino.h>

namespace Room
{
	void begin();
	void update();
	int brightness();
	int temperatureC();
	String temperatureText();
	String humidityText();
	String lightText();
	bool takeChanged();
}
