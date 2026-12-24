#pragma once
#include "myConfig.h"
#include "rotaryStep.h"

class MyRotaryEncoder
{
public:
	void init(int pin_a, int pin_b);
	uint32_t position() const;
	bool isPressed() const;
};
extern MyRotaryEncoder myRotaryClass;
