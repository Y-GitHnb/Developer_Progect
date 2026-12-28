#pragma once
#include "rotaryStep.h"
#include "../../config/device.h"

// Events are timestamped on the input core, independent of LCD flush time.
namespace Input
{
	enum Kind : uint8_t { Down, Up, Tap, Confirm, DoubleTap, Hold, Turn };
	struct Event { Kind kind; int32_t delta; uint32_t at; };

	class Gestures
	{
		RotaryButton button;
		bool waiting=false, held=false;
		uint32_t pressedAt=0, releasedAt=0, previous;
	public:
		explicit Gestures(uint32_t origin):previous(origin) {}

		template<class Emit>
		void sample(uint32_t ms, uint32_t pos, bool raw, uint32_t debounce,
					uint32_t doubleTime, uint32_t holdTime, Emit emit)
		{
			// A second press already inside the window can finish debouncing after it.
			if (waiting && !button.down && ms-releasedAt>=doubleTime &&
				!(raw && button.raw && button.changed-releasedAt<doubleTime))
			{
				waiting=false;
				emit(Confirm,0);
			}
			if (button.update(raw,ms,debounce))
			{
				if (button.down)
				{
					pressedAt=ms;
					held=false;
					emit(Down,0);
				}
				else
				{
					emit(Up,0);
					if (!held)
					{
						if (waiting)
						{
							waiting=false;
							emit(DoubleTap,0);
						}
						else
						{
							waiting=true;
							releasedAt=ms;
							emit(Tap,0);
						}
					}
				}
			}
			if (button.releasing()) return;
			const int32_t step=rotaryDelta(pos,previous);
			previous=pos;
			if (step)
			{
				if (waiting)
				{
					waiting=false;
					emit(Confirm,0);
				}
				emit(Turn,step);
			}
			if (button.down && !held && ms-pressedAt>=holdTime)
			{
				held=true;
				waiting=false;
				emit(Hold,0);
			}
		}
	};

	bool begin();
	void enable(bool active);
#if TV_DIAGNOSTICS
	uint32_t takeMaxWait();
	uint32_t takeDropped();
	uint32_t stackFree();
#endif
	void waitForEvent(uint32_t timeoutMs);
	bool take(Event &event);
}
