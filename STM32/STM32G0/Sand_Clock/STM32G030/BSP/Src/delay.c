#include "delay.h"

/**
 * @brief  微秒级延时
 * @param  nus: 延时的微秒数，范围：0~65535
 * @retval 无
 */
void delay_us(uint16_t nus)
{
	uint16_t differ;
	uint16_t ticks = nus;
	uint16_t start = __HAL_TIM_GET_COUNTER(&DELAY_TIM);

	while (1)
	{
		uint16_t now = __HAL_TIM_GET_COUNTER(&DELAY_TIM);

		if (now < start)
			differ = now + 65536 - start; // 处理计数器溢出
		else
			differ = now - start;

		if (differ >= ticks)
			break;
	}
}
