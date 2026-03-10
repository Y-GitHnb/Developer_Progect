/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    usart.h
 * @brief   This file contains all the function prototypes for
 *          the usart.c file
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
#ifndef __USART_H__
#define __USART_H__

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

	/* USER CODE BEGIN Includes */

	/* USER CODE END Includes */

	extern UART_HandleTypeDef huart1;

	/* USER CODE BEGIN Private defines */

	extern UART_HandleTypeDef *current_huart;

#define printf_usart1(...)       \
	do                           \
	{                            \
		current_huart = &huart1; \
		printf(__VA_ARGS__);     \
	} while (0)

#define REC_LENGTH 1
#define UART_TX_COUNT 64
#define UART_Rx_COUNT 200

	typedef struct
	{
		uint8_t rx_data;
		uint8_t rx_buf[UART_Rx_COUNT];
		uint8_t collect[UART_Rx_COUNT];
		struct
		{
			uint16_t finsh : 1;
			uint16_t end : 1;
			uint16_t len : 14;
		} sta;

		uint8_t tx_buf[UART_TX_COUNT];
	} Usart_Struct;

	extern Usart_Struct usart1;
	/* USER CODE END Private defines */

	void MX_USART1_UART_Init(void);

	/* USER CODE BEGIN Prototypes */
	void Usart_Message(void);

	/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __USART_H__ */
