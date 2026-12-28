#include "diagnostics.h"
#if TV_DIAGNOSTICS
#include <esp_ota_ops.h>
#include <esp_system.h>

static const char *resetName(esp_reset_reason_t reason)
{
	switch (reason)
	{
	case ESP_RST_POWERON: return "power_on";
	case ESP_RST_EXT: return "external";
	case ESP_RST_SW: return "software";
	case ESP_RST_PANIC: return "panic";
	case ESP_RST_INT_WDT: return "interrupt_wdt";
	case ESP_RST_TASK_WDT: return "task_wdt";
	case ESP_RST_WDT: return "watchdog";
	case ESP_RST_DEEPSLEEP: return "deep_sleep";
	case ESP_RST_BROWNOUT: return "brownout";
	case ESP_RST_SDIO: return "sdio";
	default: return "unknown";
	}
}

void Diagnostics::boot()
{
	Serial.begin(115200);
	TV_LOG("[V4] firmware=" SMALLTV_VERSION "\n");
	const auto reason = esp_reset_reason();
	const auto hash = esp_ota_get_app_description()->app_elf_sha256;
	TV_LOG("[V4] ms=%lu event=boot reset=%s code=%d elf=%02x%02x%02x%02x%02x%02x\n",
				  millis(), resetName(reason), int(reason),
				  hash[0], hash[1], hash[2], hash[3], hash[4], hash[5]);
}
#endif
