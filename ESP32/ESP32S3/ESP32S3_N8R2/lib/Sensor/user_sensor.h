#ifndef __USER_SENSOR_H
#define __USER_SENSOR_H

#include <Arduino.h>

#include <SPI.h>
#include <TFT_eSPI.h>

#include <lvgl.h>

#define TFT_BRIGHTNESS 100 // 屏幕亮度 0-255

extern TFT_eSPI tft;

void user_sensorInit(void);

#endif // __USER_SENSOR_H
