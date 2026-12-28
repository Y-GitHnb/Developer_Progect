#pragma once
#include <stdint.h>
#include <string.h>

namespace Slide
{
	// Flatten a partially scrolled pair for a new gesture, using no third frame.
	// y is the current page's signed top edge relative to the screen.
	inline void snapshot(uint16_t *old, const uint16_t *page, int w, int h, int y)
	{
		const size_t row = w * sizeof(uint16_t);
		if (y > 0)
		{
			memmove(old, old + (h - y) * w, y * row);
			memcpy(old + y*w, page, (h - y) * row);
		}
		else
		{
			if (y < 0)
				memmove(old + (h+y)*w, old, -y * row);
			memcpy(old, page - y*w, (h+y)*row);
		}
	}
}
