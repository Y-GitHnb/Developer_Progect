#include "user_pin.h"
#include "user_sensor.h"
#include "ui_button.h"

#include <ui.h>

void setup(void)
{
	user_pinInit();
	user_sensorInit();

	ui_init();
	ui_button_init();
}

void loop()
{
	ui_button_task();
	lv_timer_handler();
	delay(5);
}
