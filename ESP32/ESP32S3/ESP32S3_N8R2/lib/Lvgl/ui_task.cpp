#include <Arduino.h>

#include "ui_task.h"

#include "../UI/ui.h"

/**
 * @brief LVGL 任务处理函数
 *
 * 调用 LVGL 定时器处理函数以更新界面
 */
void ui_update_task(void)
{
	uint32_t wait_ms = lv_timer_handler();

	if (wait_ms == LV_NO_TIMER_READY)
	{
		wait_ms = 5;
	}

	delay(min(wait_ms, (uint32_t)20));
}
