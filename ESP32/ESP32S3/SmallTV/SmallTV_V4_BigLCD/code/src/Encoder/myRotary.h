#pragma once
#include "rotaryStep.h"
#include "device.h"

class MyRotaryEncoder
{
public:
	void init();
	uint32_t position() const;
	bool isPressed() const;
#if TV_DIAGNOSTICS
	void reportTiming() const;
#endif
};
extern MyRotaryEncoder myRotaryClass;
