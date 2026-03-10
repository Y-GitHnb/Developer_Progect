#ifndef __SERVO_H_
#define __SERVO_H_

#include "main.h"

#define TIM_SERVO htim2

void Servo_SetAngle(uint8_t Channel, uint8_t Servo_Angle);
void Servo_SetAngleSpeed(uint8_t Channel, uint8_t Servo_StartAngle, uint8_t Servo_EndAngle, short speed);

#endif
