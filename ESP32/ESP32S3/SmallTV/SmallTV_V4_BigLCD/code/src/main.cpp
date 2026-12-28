#include "Board/board.h"
#include "Board/diagnostics.h"
#include "Encoder/myRotary.h"
#include "Display/myTftLcd.h"
#include "Network/myWifi.h"
#include "Weather/weather.h"
#include "Love/myLove.h"
#include "Display/ui.h"
#include "Encoder/input.h"
#include "Love/loveLink.h"
#include "Sensors/room.h"
#include <TimeLib.h>
#if TV_DIAGNOSTICS
#include <lvgl.h>
#include <esp_heap_caps.h>
#endif

// Only the UI task owns TimeLib, LVGL, the drawing canvas and the SPI display.
static void syncClock()
{
	static time_t previous;
	static uint32_t checked=0;
	const uint32_t ms=millis();
	if (ms-checked<1000) return;
	checked=ms;
	const time_t utc = time(nullptr);
	if (utc >= 1704067200 && (!previous || utc < previous || utc - previous >= 60))
	{
		previous = utc;
		setTime(utc + timeZoneHours * SECS_PER_HOUR);
	}
}

static void services(void *)
{
	myWifiClass.connectWifi();
	for (;;)
	{
		serviceLink();
		myWifiClass.wifiReconnection();
		vTaskDelay(pdMS_TO_TICKS(50));
	}
}

#if TV_DIAGNOSTICS
struct Metrics
{
	uint32_t queueMs, uiMs, stack, drops, lvFree, lvLargest, knobStack;
	Ui::Stats screen;
};
static QueueHandle_t reports;
#endif

static void display(void *)
{
	myLcdClass.init();
	if (!Input::begin())
		TV_LOG("[RTOS] knob task unavailable\n");
	myLcdClass.setupWifiShow();
	MyLove::init();
	Room::begin();
	Weather::begin();
	if (xTaskCreatePinnedToCore(services, "services", 6144, nullptr, 1, nullptr, 0) != pdPASS)
		TV_LOG("[RTOS] network task unavailable\n");

	Input::enable(true);
#if TV_DIAGNOSTICS
	Ui::takeStats();
	uint32_t lastReport = millis(), longest = 0;
#endif
	for (;;)
	{
#if TV_DIAGNOSTICS
		const uint32_t start = millis();
#endif
		syncClock();
		myLcdClass.screenBackLight();
		const bool clockVisible=!MyLove::update();
		Weather::update(clockVisible);
		if (clockVisible)
		{
			myLcdClass.showClockData();
			myLcdClass.showGif();
		}
		Ui::tick();
#if TV_DIAGNOSTICS
		if (reports)
		{
			const uint32_t elapsed = millis() - start;
			if (elapsed > longest) longest = elapsed;
			if (start - lastReport >= 10000)
			{
				lv_mem_monitor_t pool{};
				lv_mem_monitor(&pool);
				const Metrics m{Input::takeMaxWait(), longest, uint32_t(uxTaskGetStackHighWaterMark(nullptr)),
					Input::takeDropped(),pool.free_size,pool.free_biggest_size,Input::stackFree(),Ui::takeStats()};
				xQueueOverwrite(reports, &m);
				lastReport = start;
				longest = 0;
			}
		}
#endif
		Input::waitForEvent(Ui::sliding() ? 1 : myLcdClass.isNightMode() ? 20 : 5);
	}
}

void setup()
{
#if TV_DIAGNOSTICS
	Diagnostics::boot();
#endif
	Board::begin();
	myRotaryClass.init();
#if TV_DIAGNOSTICS
	reports = xQueueCreate(1, sizeof(Metrics));
#endif
	if (xTaskCreatePinnedToCore(display, "display", 16384, nullptr, 2, nullptr, 1) != pdPASS)
		TV_LOG("[RTOS] display task unavailable\n");
}

void loop()
{
#if TV_DIAGNOSTICS
	// Serial writes happen outside the drawing task.
	Metrics m;
	if (reports && xQueueReceive(reports, &m, pdMS_TO_TICKS(1000)) == pdTRUE)
		TV_LOG("[RTOS] queueMax=%ums uiMax=%ums uiStackMin=%u heap=%u psram=%u "
					  "dropped=%u heapMin=%u largest=%u lvFree=%u lvLargest=%u refreshes=%u pixels=%u flushMax=%ums knobStackMin=%u psramMin=%u internal=%u\n",
					  unsigned(m.queueMs), unsigned(m.uiMs), unsigned(m.stack),
					  ESP.getFreeHeap(), ESP.getFreePsram(), unsigned(m.drops),
					  ESP.getMinFreeHeap(),heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
					  unsigned(m.lvFree),unsigned(m.lvLargest),unsigned(m.screen.refreshes),
					  unsigned(m.screen.pixels),unsigned(m.screen.longestMs),unsigned(m.knobStack), ESP.getMinFreePsram(),
					  heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
	if (reports) return;
#endif
	delay(1000);
}
