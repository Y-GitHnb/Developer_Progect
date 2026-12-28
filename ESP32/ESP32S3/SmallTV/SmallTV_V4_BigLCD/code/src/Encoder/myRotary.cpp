#include "Board/diagnostics.h"
#include "myRotary.h"
#include "device.h"
#include <Arduino.h>
#include <esp_timer.h>
#include <soc/gpio_reg.h>

MyRotaryEncoder myRotaryClass;
static portMUX_TYPE lockPosition = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t steps;
static RotaryDecoder decoder;
static int64_t lastEdgeUs;

static_assert(BMA_PIN < 32 && BMB_PIN < 32 && BMA_PIN != BMB_PIN, "A and B must share GPIO_IN_REG");
static inline __attribute__((always_inline)) uint8_t readAB()
{
	// One register snapshot. The second input cannot change between two reads.
	const uint32_t pins = REG_READ(GPIO_IN_REG);
	return ((pins >> BMA_PIN) & 1u) | (((pins >> BMB_PIN) & 1u) << 1);
}

static void IRAM_ATTR checkPosition()
{
	const uint8_t state = readAB();
	const int64_t nowUs = esp_timer_get_time();
	portENTER_CRITICAL_ISR(&lockPosition);
	if (lastEdgeUs && nowUs - lastEdgeUs > 250000)
		decoder.resetPending();
	lastEdgeUs = nowUs;
	steps += decoder.sample(state);
	portEXIT_CRITICAL_ISR(&lockPosition);
}

void MyRotaryEncoder::init()
{
	pinMode(BMA_PIN, INPUT_PULLUP);
	pinMode(BMB_PIN, INPUT_PULLUP);
	pinMode(BMSW_PIN, INPUT_PULLUP);
	decoder.begin(readAB());
	attachInterrupt(digitalPinToInterrupt(BMA_PIN), checkPosition, CHANGE);
	attachInterrupt(digitalPinToInterrupt(BMB_PIN), checkPosition, CHANGE);
}

uint32_t MyRotaryEncoder::position() const
{
	portENTER_CRITICAL(&lockPosition);
	const uint32_t snapshot = steps;
	portEXIT_CRITICAL(&lockPosition);
	return snapshot;
}

bool MyRotaryEncoder::isPressed() const
{
	return digitalRead(BMSW_PIN) == LOW;
}

#if TV_DIAGNOSTICS
void MyRotaryEncoder::reportTiming() const
{
	static uint32_t last, report, longest, previous, errors;
	const uint32_t nowMs = millis();
	if (last && nowMs-last > longest)
		longest = nowMs-last;
	last = nowMs;
	if (nowMs-report < 1000)
		return;
	portENTER_CRITICAL(&lockPosition);
	const uint32_t current = steps, invalid = decoder.invalid;
	portEXIT_CRITICAL(&lockPosition);
	TV_LOG("[Encoder] steps=%d invalid=%u maxPoll=%u ms\n",
		int(rotaryDelta(current, previous)), unsigned(invalid-errors), unsigned(longest));
	previous = current;
	errors = invalid;
	report = nowMs;
	longest = 0;
}
#endif
