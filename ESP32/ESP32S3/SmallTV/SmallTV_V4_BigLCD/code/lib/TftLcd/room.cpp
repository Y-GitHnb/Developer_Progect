#include "room.h"
#include "myConfig.h"
#include <Wire.h>

namespace Room
{
namespace
{
	constexpr uint8_t sht = 0x44;
	constexpr uint8_t bh = 0x23;
	bool ready, measuring, lightStarted, changed;
	uint32_t lastStart;
	float temperature = NAN, humidity = NAN, lux = NAN;

	bool command(uint8_t address, uint8_t value)
	{
		Wire.beginTransmission(address);
		Wire.write(value);
		return Wire.endTransmission() == 0;
	}

	bool validWord(const uint8_t *bytes)
	{
		uint8_t crc = 0xff;
		for (int i = 0; i < 2; ++i)
		{
			crc ^= bytes[i];
			for (int bit = 0; bit < 8; ++bit)
				crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
		}
		return crc == bytes[2];
	}

	void readClimate()
	{
		uint8_t data[6];
		temperature = humidity = NAN;
		if (Wire.requestFrom(sht, uint8_t(6)) != 6)
			return;
		for (auto &value : data)
			value = Wire.read();
		if (!validWord(data) || !validWord(data + 3))
			return;
		temperature = -45.f + 175.f * (data[0] * 256 + data[1]) / 65535.f;
		float rh = -6.f + 125.f * (data[3] * 256 + data[4]) / 65535.f;
		humidity = constrain(rh, 0.f, 100.f);
	}
}

void begin()
{
	ready = Wire.begin(sensorSda, sensorScl, 100000);
	if (!ready)
	{
		Serial.println("[V4] I2C init failed");
		return;
	}
	Wire.setTimeOut(15);
	lastStart = millis() - 2000;
	Serial.printf("[V4] I2C SDA=%d SCL=%d PSRAM=%u bytes\n", sensorSda, sensorScl, ESP.getPsramSize());
}

void update()
{
	if (!ready)
		return;
	uint32_t elapsed = millis() - lastStart;
	if (measuring)
	{
		if (elapsed < 12)
			return;
		measuring = false;
		readClimate();
		changed = true;
		return;
	}
	if (elapsed < 2000)
		return;
	lastStart = millis();
	// BH1750 连续高分辨率，首轮仅启动，下一轮读数。
	if (lightStarted && Wire.requestFrom(bh, uint8_t(2)) == 2)
	{
		int raw = Wire.read() << 8;
		raw |= Wire.read();
		float sample = raw / 1.2f;
		lux = isnan(lux) ? sample : 0.65f * lux + 0.35f * sample;
	}
	else
	{
		lux = NAN;
		lightStarted = command(bh, 0x01) && command(bh, 0x10);
	}
	measuring = command(sht, 0xfd);
	if (!measuring)
		temperature = humidity = NAN;
	changed = true;
	static int previous = -1;
	int status = (lightStarted ? 1 : 0) | (measuring ? 2 : 0);
	if (status != previous)
		Serial.printf("[V4] BH1750=%s SHT40=%s\n", lightStarted ? "ACK" : "offline", measuring ? "ACK" : "offline");
	previous = status;
}

int brightness()
{
	if (isnan(lux))
		return 150;
	return min(240, 22 + int(32.f * log1pf(lux)));
}

String temperatureText()
{
	return isnan(temperature) ? String("--") : String(temperature, 1);
}

String humidityText()
{
	return isnan(humidity) ? String("--") : String(humidity, 1);
}

bool draw(TFT_eSPI &display, uint16_t paper, uint16_t ink, uint16_t accent, bool force)
{
	if (!force && !changed)
		return false;
	changed = false;
	display.resetViewport();
	if (force)
	{
		display.drawFastVLine(241, 14, 212, accent);
		display.setTextColor(accent, paper);
		display.drawCentreString("ROOM", 281, 12, 2);
	}
	const float readings[] = {temperature, humidity, lux};
	const char *labels[] = {"TEMP / C", "RH / %", "LIGHT / lx"};
	for (int i = 0; i < 3; ++i)
	{
		int y = 43 + i * 62;
		if (force)
			display.drawCentreString(labels[i], 281, y, 2);
		display.fillRect(243, y + 20, 77, 22, paper);
		display.setTextColor(ink, paper);
		String value = isnan(readings[i]) ? "--" : String(readings[i], i == 2 ? 0 : 1);
		display.drawCentreString(value, 281, y + 21, 2);
	}
	display.setViewport(0, 0, 240, 240);
	return true;
}
}
