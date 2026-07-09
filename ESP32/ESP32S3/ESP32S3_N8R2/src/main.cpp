#include "user_pin.h"
#include "user_sensor.h"

#include "ui.h"
#include "batter.h"
#include "button.h"
#include "ui_task.h"

void setup(void)
{
	user_pinInit();
	user_sensorInit();

	ui_init();
	ui_batter_update();
	ui_button_init();
}

void loop()
{
	ui_button_task();
	ui_batter_task();

	ui_update_task();
}
