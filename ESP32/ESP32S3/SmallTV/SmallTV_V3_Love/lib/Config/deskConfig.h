#pragma once
#include <Arduino.h>

namespace Desk
{
	constexpr const char *modeNames[] = {"配网", "荷塘游鱼", "月夜", "远山归舟", "墨竹", "太空人"};
	constexpr int modeCount = sizeof(modeNames) / sizeof(modeNames[0]);
	struct Palette
	{
		uint16_t paper, ink, seal;
	};
	constexpr Palette themes[] = {
		{0, 0, 0}, {0xe75c, 0x09c5, 0xb204}, {0x1083, 0xffdd, 0xfceb}, {0xf79c, 0x20e3, 0xb1e4}, {0xffff, 0x0841, 0xa944}, {0xffff, 0x0841, 0xa944}};
	static_assert(sizeof(themes) / sizeof(themes[0]) == modeCount, "Theme count mismatch");
	constexpr uint32_t bannerMs = 5000;
}
