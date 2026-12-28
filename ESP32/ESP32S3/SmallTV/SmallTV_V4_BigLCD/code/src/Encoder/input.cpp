#include "input.h"
#include "myRotary.h"
#include "Board/board.h"
#include "Love/arcade.h"
#include "loveConfig.h"
#include <Arduino.h>
#include <atomic>

namespace Input
{
namespace
{
	QueueHandle_t events;
	std::atomic<bool> enabled(false);
#if TV_DIAGNOSTICS
	std::atomic<uint32_t> dropped{0};
	TaskHandle_t knobTask=nullptr;
	uint32_t longestWait;
#endif
	static_assert(pdMS_TO_TICKS(2)>0, "2 ms input sampling requires a faster RTOS tick");
	void poll(void *)
	{
		Gestures keys(myRotaryClass.position());
		bool ignoreUntilReleased=myRotaryClass.isPressed();
		TickType_t wake=xTaskGetTickCount();
		for (;;)
		{
			const uint32_t now=millis();
			const bool pressed=myRotaryClass.isPressed();
			if (!enabled.load() || ignoreUntilReleased)
			{
				// Do not replay gestures made during provisioning on the clock.
				keys=Gestures(myRotaryClass.position());
				ignoreUntilReleased=pressed;
			}
			else keys.sample(now,myRotaryClass.position(),pressed,
				LoveConfig::debounceMs,LoveConfig::doubleMs,LoveConfig::holdMs,
				[now](Kind kind,int32_t delta) {
					if (kind==Down && !Arcade::active()) Board::beep();
					const Event e{kind,delta,now};
#if TV_DIAGNOSTICS
					if (xQueueSend(events,&e,0)!=pdTRUE) ++dropped;
#else
					xQueueSend(events,&e,0);
#endif
				});
#if TV_DIAGNOSTICS
			myRotaryClass.reportTiming();
#endif
			vTaskDelayUntil(&wake,pdMS_TO_TICKS(2));
		}
	}
}

bool begin()
{
	events=xQueueCreate(32,sizeof(Event));
#if TV_DIAGNOSTICS
	auto *handle=&knobTask;
#else
	TaskHandle_t *handle=nullptr;
#endif
	if (events && xTaskCreatePinnedToCore(poll,"knob",4096,nullptr,4,handle,1)==pdPASS)
		return true;
	if (events) vQueueDelete(events);
	events=nullptr;
	return false;
}

void enable(bool active)
{
	enabled.store(false);
	if (events) xQueueReset(events);
#if TV_DIAGNOSTICS
	longestWait=0;
#endif
	if (active) enabled.store(true);
}

#if TV_DIAGNOSTICS
uint32_t stackFree()
{
	return knobTask ? uxTaskGetStackHighWaterMark(knobTask) : 0;
}

uint32_t takeDropped()
{
	return dropped.exchange(0);
}

uint32_t takeMaxWait()
{
	const uint32_t result=longestWait;
	longestWait=0;
	return result;
}

#endif

void waitForEvent(uint32_t timeoutMs)
{
	// Wake the UI on input without consuming or reordering the next gesture.
	Event next;
	if (events) xQueuePeek(events,&next,pdMS_TO_TICKS(timeoutMs));
	else vTaskDelay(pdMS_TO_TICKS(timeoutMs));
}

bool take(Event &event)
{
	if (!events || xQueueReceive(events,&event,0)!=pdTRUE)
		return false;
#if TV_DIAGNOSTICS
	const uint32_t elapsed=millis()-event.at;
	if (elapsed>longestWait) longestWait=elapsed;
#endif
	return true;
}
}
