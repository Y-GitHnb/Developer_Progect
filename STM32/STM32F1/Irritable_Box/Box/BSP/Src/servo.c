#include "servo.h"

/*
	此代码对应的ARR值必须为2000
	ServoCtrl(uint8_t Channel,uint8_t Servo_Angle)是直接输入角度，会将角度计算成对应的PWM
	ServoCtrl2(uint8_t Channel,float Servo_Angle,short speed)   //可设置速度型speed越小速度越慢，最终输出值只会接近期望角度
*/

/// @brief 直接设置舵机角度
/// @param Channel 通道
/// @param Servo_Angle 角度
void Servo_SetAngle(uint8_t Channel, uint8_t Servo_Angle)
{
	if (Servo_Angle > 180)
		return;

	short angle_pwm = 50 + (float)Servo_Angle / 180 * 200; // 舵机角度PWM转换公式

	switch (Channel)
	{
	case 1:															 // 电机1正转
		__HAL_TIM_SET_COMPARE(&TIM_SERVO, TIM_CHANNEL_1, angle_pwm); // 相当于一个周期内（20ms）有0.5ms高脉冲
		break;
	case 2:
		__HAL_TIM_SET_COMPARE(&TIM_SERVO, TIM_CHANNEL_2, angle_pwm);
		break;
	case 3:
		__HAL_TIM_SET_COMPARE(&TIM_SERVO, TIM_CHANNEL_3, angle_pwm);
		break;
	case 4:
		__HAL_TIM_SET_COMPARE(&TIM_SERVO, TIM_CHANNEL_4, angle_pwm);
		break;
	}
}

/// @brief 设置转速的角度旋转
/// @param Channel 通道
/// @param Servo_StartAngle 起始角度
/// @param Servo_EndAngle 结束角度
/// @param speed 转速
void Servo_SetAngleSpeed(uint8_t Channel, uint8_t Servo_StartAngle, uint8_t Servo_EndAngle, short speed)
{
	if (Servo_StartAngle > Servo_EndAngle)
		return;
	else if (Servo_EndAngle > 180)
		return;

	short angle_pwm = 50 + (Servo_EndAngle / 180 * 200);

	for (short i = Servo_StartAngle; i < angle_pwm; i += speed)
	{
		if (Channel == 1)
			__HAL_TIM_SET_COMPARE(&TIM_SERVO, TIM_CHANNEL_1, i); // 相当于一个周期内（20ms）有0.5ms高脉冲
		else if (Channel == 2)
			__HAL_TIM_SET_COMPARE(&TIM_SERVO, TIM_CHANNEL_2, i);
		else if (Channel == 3)
			__HAL_TIM_SET_COMPARE(&TIM_SERVO, TIM_CHANNEL_3, i);
		else if (Channel == 4)
			__HAL_TIM_SET_COMPARE(&TIM_SERVO, TIM_CHANNEL_4, i);

		HAL_Delay(15);
	}
}
