#include "Board/diagnostics.h"
#include "board.h"
#include <Arduino.h>
#include <driver/ledc.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <atomic>
#if WS2812_ON
#include <FastLED.h>
static CRGB leds[1];
#endif

namespace Board
{
	constexpr auto channel = static_cast<ledc_channel_t>(buzzerChannel);
	static esp_timer_handle_t cutoff;
	static std::atomic<bool> armed{false}, sounding{false};

	static void silence(void *)
	{
		// Stop the signal and force a low idle level, even if the knob task is blocked.
		ledc_stop(LEDC_LOW_SPEED_MODE, channel, 0);
		sounding.store(false);
	}

	static void shutdownSound()
	{
		armed.store(false);
		silence(nullptr);
		ledcDetachPin(buzzerPin);
		pinMode(buzzerPin, OUTPUT);
		digitalWrite(buzzerPin, LOW);
	}

	static void initSound()
	{
		pinMode(buzzerPin, OUTPUT);
		digitalWrite(buzzerPin, LOW);
		if (!keySound || !ledcSetup(buzzerChannel, 2700, 8))
			return;

		// ledcAttachPin reads the existing hardware duty on this Arduino version.
		// Configure this channel explicitly so a soft reset cannot restore a tone.
		ledc_channel_config_t pwm{};
		pwm.gpio_num = buzzerPin;
		pwm.speed_mode = LEDC_LOW_SPEED_MODE;
		pwm.channel = channel;
		pwm.timer_sel = static_cast<ledc_timer_t>((buzzerChannel / 2) % 4);
		pwm.duty = 0;
		if (ledc_channel_config(&pwm) != ESP_OK)
			return;
		silence(nullptr);

		esp_timer_create_args_t timer{};
		timer.callback = silence;
		timer.name = "key-off";
		if (esp_timer_create(&timer, &cutoff) == ESP_OK &&
			esp_register_shutdown_handler(shutdownSound) == ESP_OK)
			armed.store(true);
		else
			TV_LOG("[Board] key sound disabled: cutoff unavailable\n");
	}

	void begin()
	{
		initSound();
		ledcSetup(0, 5000, 8);
		ledcAttachPin(LCDK_PIN, 0);
		ledcWrite(0, 150);
#if WS2812_ON
		FastLED.addLeds<NEOPIXEL, WS2812_PIN>(leds, 1);
		FastLED.setBrightness(150);
		FastLED.clear(true);
#endif
	}

	void showColor(uint32_t rgb)
	{
#if WS2812_ON
		const CRGB color(rgb);
		if (leds[0] != color)
		{
			leds[0] = color;
			FastLED.show();
		}
#else
		(void)rgb;
#endif
	}

	void beep()
	{
		if (!armed.load() || sounding.exchange(true))
			return;
		ledcWrite(buzzerChannel, 64);
		if (esp_timer_start_once(cutoff, 35000) != ESP_OK)
			silence(nullptr);
	}
}
