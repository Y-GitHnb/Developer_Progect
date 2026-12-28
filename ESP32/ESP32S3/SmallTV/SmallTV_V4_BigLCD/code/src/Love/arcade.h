#pragma once
#include <stdint.h>

namespace Arcade
{
	enum Mode : uint8_t { None, Breakout, Dodge };

	void start(Mode mode, uint16_t bestScore);
	void stop();
	bool active();
	bool ended();
	Mode current();
	uint16_t best();
	bool consumeNewBest(uint16_t &outBest);

	void turn(int step);
	void click();
	void tick(uint32_t nowMs);
	bool effectActive(uint32_t nowMs, uint32_t &rgb);
}
