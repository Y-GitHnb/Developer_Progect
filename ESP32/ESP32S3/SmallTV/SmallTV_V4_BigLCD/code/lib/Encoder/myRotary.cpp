#include "myRotary.h"
#include <RotaryEncoder.h>

MyRotaryEncoder myRotaryClass;
static RotaryEncoder encoder(BMA_PIN, BMB_PIN, RotaryEncoder::LatchMode::FOUR3);
static portMUX_TYPE lockPosition = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t steps;

// 两路 CHANGE 中断只负责正交解码，主循环按快照差值处理全部档位。
static void IRAM_ATTR checkPosition()
{
	encoder.tick();
	portENTER_CRITICAL_ISR(&lockPosition);
	steps = encoder.getPosition();
	portEXIT_CRITICAL_ISR(&lockPosition);
}

void MyRotaryEncoder::init(int pin_a, int pin_b)
{
	attachInterrupt(digitalPinToInterrupt(pin_a), checkPosition, CHANGE);
	attachInterrupt(digitalPinToInterrupt(pin_b), checkPosition, CHANGE);
}

uint32_t MyRotaryEncoder::position() const
{
	portENTER_CRITICAL(&lockPosition);
	uint32_t snapshot = steps;
	portEXIT_CRITICAL(&lockPosition);
	return snapshot;
}

bool MyRotaryEncoder::isPressed() const
{
	return digitalRead(BMSW_PIN) == KEY_ON;
}
