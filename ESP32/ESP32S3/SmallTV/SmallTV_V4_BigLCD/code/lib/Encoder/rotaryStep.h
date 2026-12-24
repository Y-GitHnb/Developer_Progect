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
