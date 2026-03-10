/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2021 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

uint16_t t3_it_cnt = 0;
uint16_t t3_ic_it_cnt = 0;
uint16_t t2_it_cnt = 0;

uint8_t T3_CH1_IC_IT_FLAG = 0;
uint8_t T3_CH2_IC_IT_FLAG = 0;
uint8_t T3_CH3_IC_IT_FLAG = 0;
uint8_t T3_CH4_IC_IT_FLAG = 0;
uint8_t T2_CH3_IC_IT_FLAG = 0;

uint32_t capture_Buf[3]={0};   //捕获值
uint8_t capture_flag=0;  //设置状态标志位
uint8_t high_overload_cnt=0; //高电平期间溢出计数
uint8_t low_overload_cnt=0; //高电平期间溢出计数
uint8_t void_overload_cnt = 0;//无波形时的溢出计数
uint32_t high_time; //高电平时间
uint32_t low_time; //低电平时间
double HL_time;
double LL_time;
double fre;
double duty;


extern uint8_t send_string[32];

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;
extern DMA_HandleTypeDef hdma_usart1_rx;
extern DMA_HandleTypeDef hdma_usart1_tx;
extern UART_HandleTypeDef huart1;
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
  while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Pre-fetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */

  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */

  /* USER CODE END PendSV_IRQn 1 */
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */
  HAL_IncTick();
  /* USER CODE BEGIN SysTick_IRQn 1 */

  /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/* STM32F4xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f4xx.s).                    */
/******************************************************************************/

/**
  * @brief This function handles TIM2 global interrupt.
  */
void TIM2_IRQHandler(void)
{
  /* USER CODE BEGIN TIM2_IRQn 0 */

  /* USER CODE END TIM2_IRQn 0 */
  HAL_TIM_IRQHandler(&htim2);
  /* USER CODE BEGIN TIM2_IRQn 1 */

  /* USER CODE END TIM2_IRQn 1 */
}

/**
  * @brief This function handles TIM3 global interrupt.
  */
void TIM3_IRQHandler(void)
{
  /* USER CODE BEGIN TIM3_IRQn 0 */

  /* USER CODE END TIM3_IRQn 0 */
  HAL_TIM_IRQHandler(&htim3);
  /* USER CODE BEGIN TIM3_IRQn 1 */

  /* USER CODE END TIM3_IRQn 1 */
}

/**
  * @brief This function handles TIM4 global interrupt.
  */
void TIM4_IRQHandler(void)
{
  /* USER CODE BEGIN TIM4_IRQn 0 */

  /* USER CODE END TIM4_IRQn 0 */
  HAL_TIM_IRQHandler(&htim4);
  /* USER CODE BEGIN TIM4_IRQn 1 */

  /* USER CODE END TIM4_IRQn 1 */
}

/**
  * @brief This function handles USART1 global interrupt.
  */
void USART1_IRQHandler(void)
{
  /* USER CODE BEGIN USART1_IRQn 0 */

  /* USER CODE END USART1_IRQn 0 */
  HAL_UART_IRQHandler(&huart1);
  /* USER CODE BEGIN USART1_IRQn 1 */

  /* USER CODE END USART1_IRQn 1 */
}

/**
  * @brief This function handles DMA2 stream2 global interrupt.
  */
void DMA2_Stream2_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream2_IRQn 0 */

  /* USER CODE END DMA2_Stream2_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart1_rx);
  /* USER CODE BEGIN DMA2_Stream2_IRQn 1 */

  /* USER CODE END DMA2_Stream2_IRQn 1 */
}

/**
  * @brief This function handles DMA2 stream7 global interrupt.
  */
void DMA2_Stream7_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream7_IRQn 0 */

  /* USER CODE END DMA2_Stream7_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart1_tx);
  /* USER CODE BEGIN DMA2_Stream7_IRQn 1 */

  /* USER CODE END DMA2_Stream7_IRQn 1 */
}

/* USER CODE BEGIN 1 */



// 中断服务函数里面会自动调用这个回调函数，这个是定时器更新中断处理的函数
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM2){
//		HAL_GPIO_TogglePin(PC13_LED_GPIO_Port, PC13_LED_Pin);
		t2_it_cnt++;
	}

	if(htim->Instance == TIM3){
		//HAL_GPIO_TogglePin(PC13_LED_GPIO_Port, PC13_LED_Pin);
//		if(capture_flag == 1)
//			high_overload_cnt++;//记录溢出次数
//		else if(capture_flag == 2)
//			low_overload_cnt++;//记录溢出次数
//		else{
//			void_overload_cnt++;
//		}
//		
//		if(high_overload_cnt > 45 || low_overload_cnt > 45 || void_overload_cnt > 45){//大于3s(3000000/65535) = 45.78左右了
//			HL_time = 0;//转毫秒
//			LL_time = 0;//转毫秒
//			fre = 0;//转Hz
//			duty = 0;//转百分制
//			capture_flag=0;//清空标志位
//			high_overload_cnt=0;//清空溢出计数
//			low_overload_cnt=0;//清空溢出计数
//			void_overload_cnt = 0;//清空溢出计数
//			sprintf((char *)send_string, "Access a wave!\r\n");//发送提示
//			HAL_UART_Transmit_DMA(&huart1, send_string, strlen(send_string));//发送提示
//		}
  }
	
	if(htim->Instance == TIM4){
		HAL_GPIO_TogglePin(PC13_LED_GPIO_Port, PC13_LED_Pin);
	}

	

}

// 定时器输入捕获中断处理回调函数，该函数在 HAL_TIM_IRQHandler(TIM_HandleTypeDef *htim) 中会被调用
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM3){
		//HAL_GPIO_TogglePin(PC13_LED_GPIO_Port, PC13_LED_Pin);
	
		t3_ic_it_cnt++;//记录进入IC中断次数
		  if(htim->Channel==HAL_TIM_ACTIVE_CHANNEL_1)
				T3_CH1_IC_IT_FLAG = 1;//表示TPAD重置后进入了一次IC中断
			if(htim->Channel==HAL_TIM_ACTIVE_CHANNEL_2)
				T3_CH2_IC_IT_FLAG = 1;//表示TPAD重置后进入了一次IC中断
			if(htim->Channel==HAL_TIM_ACTIVE_CHANNEL_3)
				T3_CH3_IC_IT_FLAG = 1;//表示TPAD重置后进入了一次IC中断
			if(htim->Channel==HAL_TIM_ACTIVE_CHANNEL_4)
				T3_CH4_IC_IT_FLAG = 1;//表示TPAD重置后进入了一次IC中断

//		switch(capture_flag){
//			
//			case 0://刚开始捕捉，现在捕捉到了第一个上升沿
//				capture_Buf[0] = HAL_TIM_ReadCapturedValue(&htim3, TIM_CHANNEL_1);  //得到捕获值
//				__HAL_TIM_SET_CAPTUREPOLARITY(&htim3,TIM_CHANNEL_1, TIM_ICPOLARITY_FALLING);  //设置下降沿捕获
//				capture_flag = 1;//表示已经捕捉到了第一个上升沿
//				break; 
//			
//			case 1: //之前捕捉到了第一个上升沿，现在捕捉到了第一个下降沿
//				capture_Buf[1] = HAL_TIM_ReadCapturedValue(&htim3, TIM_CHANNEL_1);  //得到捕获值
//				__HAL_TIM_SET_CAPTUREPOLARITY(&htim3,TIM_CHANNEL_1, TIM_ICPOLARITY_RISING);  //设置上升沿捕获
//				capture_flag = 2;//表示已经捕捉到了第一个下降沿
//				break; 
//			
//			case 2: //之前捕捉到了第一个下降沿，现在捕捉到了第二个上升沿
//				capture_Buf[2] = HAL_TIM_ReadCapturedValue(&htim3, TIM_CHANNEL_1);  //得到捕获值
//				capture_flag = 3;//表示已经捕捉到了第二个上升沿
//				HAL_TIM_IC_Stop_IT(&htim3, TIM_CHANNEL_1);  //停止输入捕获
//				
//				break;
//			
//			default:
//				break;
//		}


	}
	if(htim->Instance == TIM2){
		if(htim->Channel==HAL_TIM_ACTIVE_CHANNEL_3)
		T2_CH3_IC_IT_FLAG = 1;
	}
	
	
}	

/*
用于检测完一次波形后进行计算
可以根据TIM3的分频来调节频率检测范围
*/
void Calculate_Wave_Data(void)
{
	if(capture_flag == 3){//已经完整捕获完一次波形
		
		high_time = high_overload_cnt*0xffff + capture_Buf[1] - capture_Buf[0];  //高电平时间
		HL_time = high_time*0.001;//转毫秒	
		
		low_time = low_overload_cnt*0xffff + capture_Buf[2] - capture_Buf[1];  //低电平时间
		LL_time = low_time*0.001;//转毫秒
	
		fre = 1/(HL_time + LL_time)*1000;//转Hz
		duty = HL_time/(HL_time + LL_time)*100;//转百分制
		
//		if(high_time > 1000000 || LL_time > 1000000){
//			sprintf((char *)send_string, "0: %d, 1: %d, 2: %d, cc: %d, hoc: %d, loc: %d\r\n", capture_Buf[0], capture_Buf[1], capture_Buf[2], capture_flag, high_overload_cnt, low_overload_cnt);	
//			HAL_UART_Transmit_DMA(&huart1, send_string, strlen(send_string));
//			while(1);
//		}
			
		
		sprintf((char *)send_string, "Fre: %7.5fHz, Wid: %4.5f%%, HH: %7.5fms, LL: %7.5fms\r\n", fre, duty, HL_time, LL_time);	
		HAL_UART_Transmit_DMA(&huart1, send_string, strlen(send_string));
		

		capture_flag=0;//清空标志位
		high_overload_cnt=0;//清空溢出计数
		low_overload_cnt=0;//清空溢出计数
		void_overload_cnt = 0;//清空溢出计数
		HAL_TIM_IC_Start_IT(&htim3,TIM_CHANNEL_1);//重新开启捕获
		
	}

}



/* USER CODE END 1 */
/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
