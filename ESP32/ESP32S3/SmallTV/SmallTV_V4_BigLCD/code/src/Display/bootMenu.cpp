#include "Clock/face.h"
#include "Encoder/input.h"
#include "Encoder/myRotary.h"
#include "ui.h"
#include <Arduino.h>
#if TV_DIAGNOSTICS && defined(ARDUINO_ARCH_ESP32)
#include "Board/diagnostics.h"
#endif

// Own the input queue while the menu is visible. Discard subsequent gestures
// during the splash and provisioning, until the desktop enables input again.
Desk::Theme Desk::selectMode(Theme saved, bool &selecting)
{
	const int first = menuIndex(saved);
	bool pressed = false, confirmed = false;
	selecting = false;
	int last = -1, lastSeconds = -1;
	int item = first;

	Input::enable(true);
	const uint32_t start = millis();
	while (true)
	{
		const uint32_t nowMs = millis();
		Input::Event event;
		int delta = 0;
		uint32_t turnAt=nowMs;
		while (Input::take(event))
		{
			if (event.kind == Input::Down)
			{
				pressed = selecting = true;
				Ui::press(true);
			}
			else if (event.kind == Input::Up)
			{
				confirmed = true;
				break;
			}
			else if (event.kind == Input::Turn && !pressed)
			{
				delta += event.delta;
				turnAt=event.at;
				selecting = true;
			}
		}
		item = rotaryIndex(item, delta, modeCount);
		if (confirmed) break;
		const uint32_t elapsed = nowMs - start;
		const int seconds = selecting ? 0 : 6 - int(elapsed / 1000);
		if (item != last || seconds != lastSeconds)
		{
			if (last >= 0 && item != last)
				Ui::slide(delta,turnAt);
			Face::menuPage(item,seconds);
			last = item;
			lastSeconds = seconds;
		}
		if (!selecting && elapsed >= 6000 && !myRotaryClass.isPressed())
			break;
		Ui::tick();
#if TV_DIAGNOSTICS && defined(ARDUINO_ARCH_ESP32)
		static bool firstFrameSent=false;
		if (!firstFrameSent && Ui::takeStats().refreshes)
		{
			firstFrameSent=true;
			Diagnostics::event("menu_frame_sent");
		}
#endif
		delay(2);
	}
	Input::enable(false);
	Ui::settle();
	Ui::press(false);
	return menu[item].theme;
}
