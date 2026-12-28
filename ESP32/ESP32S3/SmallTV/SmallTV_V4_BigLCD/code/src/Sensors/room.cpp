#include "Board/diagnostics.h"
#include "room.h"
#include "device.h"
#include <Wire.h>

namespace Room
{
namespace
{
	constexpr uint8_t sht = 0x44;
	constexpr uint8_t bh = 0x23;
	enum class Phase { Idle, StartLight, SetLightMode, Climate };
	Phase phase = Phase::Idle;
	struct Reading { float temperature, humidity, lux; };
	Reading displayed{NAN, NAN, NAN};
	int autoDuty=150;
	QueueHandle_t mailbox;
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

static void initWire()
{
	ready = Wire.begin(sensorSda, sensorScl, 100000);
	if (!ready)
	{
		TV_LOG("[V4] I2C init failed\n");
		return;
	}
	Wire.setTimeOut(15);
	lastStart = millis() - 2000;
	TV_LOG("[V4] I2C SDA=%d SCL=%d PSRAM=%u bytes\n", sensorSda, sensorScl, ESP.getPsramSize());
}

static void sample()
{
	if (!ready)
		return;
	// Issue at most one I2C transaction per loop. A disconnected light sensor
	// must not stack several bus timeouts ahead of the next encoder poll.
	switch (phase)
	{
	case Phase::Idle:
		if (millis() - lastStart < 2000)
			return;
		lastStart = millis();
		measuring = command(sht, 0xfd);
		if (!measuring)
			temperature = humidity = NAN;
		phase = Phase::StartLight;
		return;
	case Phase::StartLight:
		if (!lightStarted)
		{
			phase = command(bh, 0x01) ? Phase::SetLightMode : Phase::Climate;
			return;
		}
		if (Wire.requestFrom(bh, uint8_t(2)) == 2)
		{
			int raw = Wire.read() << 8;
			raw |= Wire.read();
			const float sample = raw / 1.2f;
			lux = isnan(lux) ? sample : 0.65f * lux + 0.35f * sample;
			phase = Phase::Climate;
		}
		else
		{
			lux = NAN;
			lightStarted = false; // Try powering up again on the next pass.
		}
		return;
	case Phase::SetLightMode:
		lightStarted = command(bh, 0x10);
		phase = Phase::Climate;
		return;
	case Phase::Climate:
		if (measuring && millis() - lastStart < 12)
			return;
		if (measuring)
			readClimate();
		const Reading result{temperature, humidity, lux};
		xQueueOverwrite(mailbox, &result);
		phase = Phase::Idle;
		break;
	}
#if TV_DIAGNOSTICS
	static int previous = -1;
	int status = (lightStarted ? 1 : 0) | (measuring ? 2 : 0);
	if (status != previous)
		TV_LOG("[V4] BH1750=%s SHT40=%s\n", lightStarted ? "ACK" : "offline", measuring ? "ACK" : "offline");
	previous = status;
#endif
}

static void sensorTask(void *)
{
	initWire();
	for (;;)
	{
		sample();
		vTaskDelay(pdMS_TO_TICKS(phase == Phase::Idle ? 50 : 5));
	}
}

void begin()
{
	mailbox = xQueueCreate(1, sizeof(Reading));
	if (!mailbox || xTaskCreatePinnedToCore(sensorTask, "sensors", 4096, nullptr, 2, nullptr, 0) != pdPASS)
	{
		if (mailbox) vQueueDelete(mailbox);
		mailbox = nullptr;
		TV_LOG("[RTOS] sensor task unavailable\n");
	}
}

void update()
{
	if (mailbox && xQueueReceive(mailbox, &displayed, 0) == pdTRUE)
	{
		autoDuty=isnan(displayed.lux) ? 150 : min(240,22+int(32.f*log1pf(displayed.lux)));
		changed = true;
	}
}

int brightness()
{
	return autoDuty;
}

int temperatureC() { return isnan(displayed.temperature) ? -127 : int(roundf(displayed.temperature)); }

String temperatureText()
{
	return isnan(displayed.temperature) ? String("--") : String(displayed.temperature, 1);
}

String humidityText()
{
	return isnan(displayed.humidity) ? String("--") : String(displayed.humidity, 1);
}

String lightText()
{
	if (isnan(displayed.lux))
		return "-- lx";
	return displayed.lux >= 9999.5f ? String(displayed.lux / 1000.f, 1) + "klx" : String(displayed.lux, 0) + " lx";
}

bool takeChanged()
{
	const bool dirty = changed;
	changed = false;
	return dirty;
}
}
