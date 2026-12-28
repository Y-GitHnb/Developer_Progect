#pragma once
#include <stdint.h>

// Positions are unsigned so subtraction wraps at the counter boundary.
inline int32_t rotaryDelta(uint32_t current, uint32_t previous)
{
	return static_cast<int32_t>(current - previous);
}

inline int rotaryIndex(int index, int32_t delta, int count)
{
	return (index + delta % count + count) % count;
}

// FOUR3 detent, A in bit 0 and B in bit 1. Tolerate a single missed edge
// (common on the first turn after sitting idle) without discarding the detent,
// while still rejecting bounce and half-turn reversals back to idle (11).
struct RotaryDecoder
{
	uint8_t previous = 3;
	int8_t quarters = 0;
	uint32_t invalid = 0;

	void begin(uint8_t state)
	{
		previous = state;
		quarters = 0;
		invalid = 0;
	}

	__attribute__((always_inline)) inline void resetPending()
	{
		quarters = 0;
	}

	__attribute__((always_inline)) inline int sample(uint8_t state)
	{
		const uint8_t from = previous;
		if (state == from)
			return 0;
		previous = state;
		if ((from ^ state) == 3)
		{
			++invalid;
		}
		else
		{
			const int8_t dir = ((from & 1) ^ (state >> 1)) ? 1 : -1;
			if ((dir > 0 && quarters < 16) || (dir < 0 && quarters > -16))
				quarters += dir;
		}
		if (state != 3)
			return 0;
		const int step = quarters >= 2 ? 1 : quarters <= -2 ? -1 : 0;
		quarters = 0;
		return step;
	}
};


// Keep detents accumulated during release debounce. A short click must be
// applied to the current page before the first turn selects an option.
struct RotaryButton
{
	bool raw = false;
	bool down = false;
	uint32_t changed = 0;

	bool update(bool pressed, uint32_t ms, uint32_t debounce)
	{
		if (pressed != raw)
		{
			raw = pressed;
			changed = ms;
		}
		if (raw == down || ms - changed < debounce)
			return false;
		down = raw;
		return true;
	}

	bool releasing() const { return down && !raw; }
};
