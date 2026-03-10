#include "beep.h"

/// @brief 改变PWM频率
/// @param freq 取值31-65535
void beep_SetFreq(uint16_t freq)
{
	uint32_t Period = BELL_PWM_FREQ / freq; // 0-65535
	uint16_t Pulse = Period / 2;

	HAL_TIM_PWM_Init(&BEEP_TIM);					// 初始化定时器的PWM模式
	HAL_TIM_PWM_Start(&BEEP_TIM, BEEP_TIM_CHANNEL); // 启动定时器的PWM模式

	// 设置自动重载值、频率
	__HAL_TIM_SET_AUTORELOAD(&BEEP_TIM, Period - 1);
	__HAL_TIM_SET_COMPARE(&BEEP_TIM, BEEP_TIM_CHANNEL, Pulse);
}

void beep_off(void)
{
	HAL_TIM_PWM_Stop(&BEEP_TIM, BEEP_TIM_CHANNEL); // 停止定时器的PWM输出
}

/// @brief 蜂鸣器工作
/// @param beep_frq 蜂鸣器频率，2000占空比50% 取值31-65535
/// @param beep_time 发声持续时间
void beep_on(uint16_t freq, uint32_t beep_time)
{
	beep_SetFreq(freq);
	HAL_Delay(beep_time);
	beep_off();
}
