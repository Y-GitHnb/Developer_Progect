#include "delay.h"

static uint16_t fac_us = 0;
static uint16_t fac_ms = 0;

void delay_init()
{
	SysTick->CTRL = 0;
	HAL_SYSTICK_CLKSourceConfig(SYSTICK_CLKSOURCE_HCLK_DIV8);
	fac_us = SystemCoreClock / 1000000 * 9;
	fac_ms = fac_us * 1000;
}

// 1 = 2.1us
// 10 = 11.1us
// 100 = 101.1us
void delay_us(uint32_t nus)
{
	uint32_t ticks;
	uint32_t told, tnow, tcnt = 0;
	uint32_t reload = SysTick->LOAD;
	ticks = nus * fac_us;
	told = SysTick->VAL;

	while (1)
	{
		tnow = SysTick->VAL;
		if (tnow != told)
		{
			if (tnow < told)
				tcnt += told - tnow;
			else
				tcnt += reload - tnow + told;
			told = tnow;
			if (tcnt >= ticks)
				break;
		}
	}
}

void delay_ms(uint16_t nms)
{
	uint32_t temp;
	SysTick->LOAD = (uint32_t)nms * fac_ms; // 加载的时间
	SysTick->VAL = 0x00;					// 清空计数器
	SysTick->CTRL = 0x01;					// 开始倒数
	temp = SysTick->CTRL;
	while ((temp & 0x01) && (!(temp & (1 << 16))))
		temp = SysTick->CTRL;
	SysTick->CTRL = 0x00; // 关闭计数器
	SysTick->VAL = 0X00;  // 清空计数器
}
