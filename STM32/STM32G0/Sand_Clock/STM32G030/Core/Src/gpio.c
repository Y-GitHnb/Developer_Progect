/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    gpio.c
 * @brief   This file provides code for the configuration
 *          of all used GPIO pins.
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "gpio.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure GPIO                                                             */
/*----------------------------------------------------------------------------*/
/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/** Configure pins as
 * Analog
 * Input
 * Output
 * EVENT_OUT
 * EXTI
 */
void MX_GPIO_Init(void)
{

	GPIO_InitTypeDef GPIO_InitStruct = {0};

	/* GPIO Ports Clock Enable */
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(GPIOB, SOFT_I2C1_SCL_Pin | SOFT_I2C1_SDA_Pin, GPIO_PIN_RESET);

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(GPIOA, SPI1_NSS1_Pin | SPI1_NSS2_Pin, GPIO_PIN_SET);

	/*Configure GPIO pins : SOFT_I2C1_SCL_Pin SOFT_I2C1_SDA_Pin */
	GPIO_InitStruct.Pin = SOFT_I2C1_SCL_Pin | SOFT_I2C1_SDA_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	/*Configure GPIO pins : KEY_LightUp_Pin KEY_LightDown_Pin KEY_TimeUp_Pin */
	GPIO_InitStruct.Pin = KEY_LightUp_Pin | KEY_LightDown_Pin | KEY_TimeUp_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	/*Configure GPIO pins : SPI1_NSS1_Pin SPI1_NSS2_Pin */
	GPIO_InitStruct.Pin = SPI1_NSS1_Pin | SPI1_NSS2_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	/*Configure GPIO pin : KEY_TimeDown_Pin */
	GPIO_InitStruct.Pin = KEY_TimeDown_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(KEY_TimeDown_GPIO_Port, &GPIO_InitStruct);

	/* EXTI interrupt init*/
	HAL_NVIC_SetPriority(EXTI0_1_IRQn, 2, 0);
	HAL_NVIC_EnableIRQ(EXTI0_1_IRQn);

	HAL_NVIC_SetPriority(EXTI2_3_IRQn, 2, 0);
	HAL_NVIC_EnableIRQ(EXTI2_3_IRQn);

	HAL_NVIC_SetPriority(EXTI4_15_IRQn, 2, 0);
	HAL_NVIC_EnableIRQ(EXTI4_15_IRQn);
}

/* USER CODE BEGIN 2 */
/// @brief °´¼ü´¦Àí
/// @param
void Read_GetKey(void)
{
	if (key_mode_flag)
	{
		beep_on(SOUND_FREQ, SOUND_TIME);

		key_mode_flag = 0;
		Sys_mode++;

		if (Sys_mode > 3)
			Sys_mode = 0;

		if (Sys_mode == 2)
		{
			dispCode_Save_Arr(show_one_arr, 27);
			show_one_arr[0][0] = 0;
			show_one_arr[0][1] = 0;
			show_one_arr[1][0] = 0;
			show_one_arr[1][1] = 0;

			dispCode_Save_Arr(show_tow_arr, 28);

			MAX7219_ShowDot(show_one_arr, show_tow_arr);

			beep_on(1046, 100);
			beep_on(1175, 100);
			beep_on(1318, 100);
			m_FrameCounter = 0xFFFF;
		}
	}

	else if (key_add_flag)
	{
		beep_on(SOUND_FREQ, SOUND_TIME);

		key_add_flag = 0;

		Write_Max7219_Bright(++max7219_bright);
	}

	else if (key_minus_flag)
	{
		beep_on(SOUND_FREQ, SOUND_TIME);

		key_minus_flag = 0;

		Write_Max7219_Bright(--max7219_bright);
	}
}

void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{
	switch (GPIO_Pin)
	{
	case KEY_LightUp_Pin:
		key_add_flag = 1;
		break;
	case KEY_LightDown_Pin:
		key_minus_flag = 1;
		break;
	case KEY_TimeDown_Pin:
		key_mode_flag = 1;
		break;
	case KEY_TimeUp_Pin:
		break;
	}
}

/* USER CODE END 2 */
