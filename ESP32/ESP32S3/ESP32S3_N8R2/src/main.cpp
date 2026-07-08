#include "user_pin.h"
#include "user_sensor.h"
#include "button.h"
#include "batter.h"

#include <ui.h>

void setup(void)
{
	user_pinInit();	   // 引脚
	user_sensorInit(); // 外设

	ui_init();		  // 页面
	ui_button_init(); // 按键
	ui_batter_init(); // 电池
}

void loop()
{
	ui_button_task();
	ui_batter_task();

	ui_task();
}
