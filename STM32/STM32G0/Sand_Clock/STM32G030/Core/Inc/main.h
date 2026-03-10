/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.h
 * @brief          : Header for main.c file.
 *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32g0xx_hal.h"

	/* Private includes ----------------------------------------------------------*/
	/* USER CODE BEGIN Includes */

	/* USER CODE END Includes */

	/* Exported types ------------------------------------------------------------*/
	/* USER CODE BEGIN ET */

	/* USER CODE END ET */

	/* Exported constants --------------------------------------------------------*/
	/* USER CODE BEGIN EC */
	extern uint8_t key_add_flag, key_minus_flag, key_mode_flag;
	extern int16_t Sys_direction;
	extern uint8_t Sys_mode;
	extern uint16_t m_FrameCounter;

	/* USER CODE END EC */

	/* Exported macro ------------------------------------------------------------*/
	/* USER CODE BEGIN EM */

	/* USER CODE END EM */

	/* Exported functions prototypes ---------------------------------------------*/
	void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define SOFT_I2C1_SCL_Pin GPIO_PIN_8
#define SOFT_I2C1_SCL_GPIO_Port GPIOB
#define SOFT_I2C1_SDA_Pin GPIO_PIN_9
#define SOFT_I2C1_SDA_GPIO_Port GPIOB
#define KEY_LightUp_Pin GPIO_PIN_0
#define KEY_LightUp_GPIO_Port GPIOA
#define KEY_LightUp_EXTI_IRQn EXTI0_1_IRQn
#define KEY_LightDown_Pin GPIO_PIN_1
#define KEY_LightDown_GPIO_Port GPIOA
#define KEY_LightDown_EXTI_IRQn EXTI0_1_IRQn
#define SPI1_NSS1_Pin GPIO_PIN_4
#define SPI1_NSS1_GPIO_Port GPIOA
#define SPI1_CLK_Pin GPIO_PIN_5
#define SPI1_CLK_GPIO_Port GPIOA
#define SPI1_MOS_Pin GPIO_PIN_7
#define SPI1_MOS_GPIO_Port GPIOA
#define BEEP_Pin GPIO_PIN_0
#define BEEP_GPIO_Port GPIOB
#define SPI1_NSS2_Pin GPIO_PIN_11
#define SPI1_NSS2_GPIO_Port GPIOA
#define KEY_TimeUp_Pin GPIO_PIN_12
#define KEY_TimeUp_GPIO_Port GPIOA
#define KEY_TimeUp_EXTI_IRQn EXTI4_15_IRQn
#define KEY_TimeDown_Pin GPIO_PIN_3
#define KEY_TimeDown_GPIO_Port GPIOB
#define KEY_TimeDown_EXTI_IRQn EXTI2_3_IRQn

/* USER CODE BEGIN Private defines */
#include "headfile.h"

	/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
