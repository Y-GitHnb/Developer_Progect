/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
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
#include "main.h"
#include "spi.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t key_add_flag = 0, key_minus_flag = 0, key_mode_flag = 0; // 按键标志位

uint8_t Sys_mode = 0;	   // 0T		1待机眨眼	2沙漏
int16_t Sys_direction = 0; // 旋转方向
uint8_t moved_flag = 0;	   // 粒子移动标志位
uint8_t transmit_flag = 0; // 传递粒子标志

uint8_t m_FrameDelay = 66;	 // 帧延迟，表示每秒的帧数（例如 60 表示每秒 60 帧）
int8_t m_DropDelay = 21;	 // 下落延迟，表示粒子下落的间隔帧数
uint16_t m_FrameCounter = 0; // 当前帧计数器，记录从上次操作以来经过的帧数

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{

	/* USER CODE BEGIN 1 */

	/* USER CODE END 1 */

	/* MCU Configuration--------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */

	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */

	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_SPI1_Init();
	MX_TIM3_Init();
	MX_TIM14_Init();
	/* USER CODE BEGIN 2 */

	HAL_TIM_Base_Start(&DELAY_TIM);

	beep_on(SOUND_FREQ, SOUND_TIME);
	HAL_Delay(100);

	if (MPU_Init() != HAL_OK)
	{
		while (1)
		{
			beep_on(SOUND_FREQ, SOUND_TIME);
			HAL_Delay(100);
		}
	}

	MAX7219_Init();
	dispCode_Save_Arr(show_one_arr, 23);
	dispCode_Save_Arr(show_tow_arr, 25);
	MAX7219_ShowDot(show_one_arr, show_tow_arr);

	HAL_Delay(1000);

	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{
		Read_GetKey();
		MAX7219_Get_Rotation();

		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
		if (Sys_mode == 0)
		{
			dispCode_Save_Arr(show_one_arr, 21);
			dispCode_Save_Arr(show_tow_arr, 22);
		}

		else if (Sys_mode == 1)
		{
			uint8_t eye_delay = rand() % 5 + 5;

			if (m_FrameCounter >= 1000 / 66 * eye_delay)
			{
				MAX7219_Blink();
				m_FrameCounter = 0;
			}
			else
				MAX7219_OpenEyes();
		}

		else if (Sys_mode == 2)
		{
			moved_flag = MAX7219_Update_Salo(); // 矩阵中是否有粒子移动

			if (m_FrameCounter >= 1000 / m_FrameDelay * 21 ||
				(m_DropDelay == 21 && m_FrameCounter >= 1000 / m_FrameDelay))
			{
				transmit_flag = Drop_Particle();
				if (transmit_flag)
					m_FrameCounter = 0;
			}

			// 在沙漏的某一边（矩阵）为空时，重新填充沙子，并清空另一边
			if (m_DropDelay == 21 && moved_flag == 0 && transmit_flag == 0)
			{
				if (MAX7219_Is_Empty(show_one_arr) && Sys_direction == 0)
				{
					dispCode_Save_Arr(show_one_arr, 27);
					show_one_arr[0][0] = 0;
					show_one_arr[0][1] = 0;
					show_one_arr[1][0] = 0;
					show_one_arr[1][1] = 0;
					dispCode_Save_Arr(show_tow_arr, 28);
				}
				else if (MAX7219_Is_Empty(show_tow_arr) && Sys_direction == 180)
				{
					dispCode_Save_Arr(show_tow_arr, 27);
					show_tow_arr[0][0] = 0;
					show_tow_arr[0][1] = 0;
					show_tow_arr[1][0] = 0;
					show_tow_arr[1][1] = 0;
					dispCode_Save_Arr(show_one_arr, 28);
				}
			}
			else if (moved_flag == 0 && transmit_flag == 0 && (Sys_direction == 0 || Sys_direction == 180)) // 漏沙结束后切换到模式2
			{
				beep_on(1318, 100);
				beep_on(1175, 100);
				beep_on(1046, 100);
				m_FrameCounter = 0;
				Sys_mode = 1;
			}
		}

		MAX7219_ShowDot(show_one_arr, show_tow_arr);
		HAL_Delay(66);
		m_FrameCounter++;
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void)
{
	RCC_OscInitTypeDef RCC_OscInitStruct = {0};
	RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

	/** Configure the main internal regulator output voltage
	 */
	HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
	RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
	RCC_OscInitStruct.PLL.PLLN = 8;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
	{
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void)
{
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1)
	{
	}
	/* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line)
{
	/* USER CODE BEGIN 6 */
	/* User can add his own implementation to report the file name and line number,
	   ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
	/* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
