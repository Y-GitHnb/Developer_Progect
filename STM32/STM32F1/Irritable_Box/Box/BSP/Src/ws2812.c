#include "ws2812.h"

#define LED_NUMS 1							   // led 数量
#define LED_DATA_LEN 24						   // led 长度，单个需要24bits
#define WS2812_DATA_LEN LED_NUMS *LED_DATA_LEN // ws2812灯条需要的数组长度

// uint16_t static RGB_buffur[RESET_PULSE + WS2812_DATA_LEN] = { 0 };
uint16_t RGB_buffur[RESET_PULSE + WS2812_DATA_LEN] = {0};

uint16_t static num_data = 84 + LED_NUMS * 24;

void ws2812_set_RGB(uint8_t R, uint8_t G, uint8_t B, uint16_t num)
{
	uint16_t *p = (RGB_buffur + RESET_PULSE) + (num * LED_DATA_LEN);

	for (uint16_t i = 0; i < 8; i++)
	{
		p[i] = (G << i) & (0x80) ? ONE_PULSE : ZERO_PULSE;
		p[i + 8] = (R << i) & (0x80) ? ONE_PULSE : ZERO_PULSE;
		p[i + 16] = (B << i) & (0x80) ? ONE_PULSE : ZERO_PULSE;
	}
}

/*ws2812 初始化*/
void WS2812_Init(void)
{
	for (uint8_t i = 0; i < LED_NUMS; i++)
	{
		ws2812_set_RGB(0x00, 0x00, 0x00, i); //

		// ws2812_set_RGB(0x50, 0x50, 0x50, i); // 0x50 小灯最亮
	}
	HAL_TIM_PWM_Start_DMA(&TIM_WS2812, TIM_CHANNEL_WS2812, (uint32_t *)RGB_buffur, (num_data));
}

/*全亮红灯*/
void WS2812_red(void)
{
	for (uint8_t i = 0; i < LED_NUMS; i++)
	{
		ws2812_set_RGB(0x22, 0x00, 0x00, i);
	}
	HAL_TIM_PWM_Start_DMA(&TIM_WS2812, TIM_CHANNEL_WS2812, (uint32_t *)RGB_buffur, (num_data));
}

/*全亮绿灯*/
void WS2812_green(void)
{
	for (uint8_t i = 0; i < LED_NUMS; i++)
	{
		ws2812_set_RGB(0x00, 0x22, 0x00, i);
	}
	HAL_TIM_PWM_Start_DMA(&TIM_WS2812, TIM_CHANNEL_WS2812, (uint32_t *)RGB_buffur, (num_data));
}

/*全亮蓝灯*/
void WS2812_blue(void)
{
	for (uint8_t i = 0; i < LED_NUMS; i++)
	{
		ws2812_set_RGB(0x00, 0x00, 0x22, i);
	}
	HAL_TIM_PWM_Start_DMA(&TIM_WS2812, TIM_CHANNEL_WS2812, (uint32_t *)RGB_buffur, (num_data));
}

/*全灭灯*/
void WS2812_black(void)
{
	for (uint8_t i = 0; i < LED_NUMS; i++)
	{
		ws2812_set_RGB(0x00, 0x00, 0x00, i);
	}
	HAL_TIM_PWM_Start_DMA(&TIM_WS2812, TIM_CHANNEL_WS2812, (uint32_t *)RGB_buffur, (num_data));
}

void WS2812_example(void)
{
	// #1.填充数组
	ws2812_set_RGB(0x22, 0x00, 0x00, 0); // 红
	ws2812_set_RGB(0x00, 0x22, 0x00, 1); // 绿
	ws2812_set_RGB(0x00, 0x00, 0x22, 2); // 蓝
	ws2812_set_RGB(0x22, 0x22, 0x22, 3); // 白

	// #2.传输数据
	HAL_TIM_PWM_Start_DMA(&TIM_WS2812, TIM_CHANNEL_WS2812, (uint32_t *)RGB_buffur, (176));

	// #3.延时：使效果可以被观察
	HAL_Delay(500);

	ws2812_set_RGB(0x22, 0x22, 0x22, 0); // 白
	ws2812_set_RGB(0x22, 0x00, 0x00, 1); // 红
	ws2812_set_RGB(0x00, 0x22, 0x00, 2); // 绿
	ws2812_set_RGB(0x00, 0x00, 0x22, 3); // 蓝

	HAL_TIM_PWM_Start_DMA(&TIM_WS2812, TIM_CHANNEL_WS2812, (uint32_t *)RGB_buffur, (176));

	HAL_Delay(500);
}

void WS2812_example_all(void)
{
	WS2812_red();
	HAL_Delay(200);

	WS2812_green();
	HAL_Delay(200);

	WS2812_blue();
	HAL_Delay(200);

	WS2812_black();
	HAL_Delay(200);
}

void WS2812_example_allCor(void)
{
	uint8_t x, y, z;

	for (x = 0; x <= 255; x += 50)
	{
		for (y = 0; y <= 255; y += 30)
		{
			for (z = 0; z <= 255; z += 10)
			{
				ws2812_set_RGB(x, y, z, 0);
				HAL_TIM_PWM_Start_DMA(&TIM_WS2812, TIM_CHANNEL_WS2812, (uint32_t *)RGB_buffur, (num_data));
				HAL_Delay(200);
			}
		}
	}
}

void WS2812_change(void)
{
	static uint8_t ws2812_flag = 1;

	switch (ws2812_flag++)
	{
	case 1:
		WS2812_red();
		break;
	case 2:
		WS2812_green();
		break;
	case 3:
		WS2812_blue();
		break;
	case 4:
		ws2812_set_RGB(0x22, 0x22, 0x22, 0);
		HAL_TIM_PWM_Start_DMA(&TIM_WS2812, TIM_CHANNEL_WS2812, (uint32_t *)RGB_buffur, (num_data));
		break;
	}

	if (ws2812_flag > 4)
		ws2812_flag = 1;
}
