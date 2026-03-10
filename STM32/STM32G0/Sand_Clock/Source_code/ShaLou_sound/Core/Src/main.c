/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2023 STMicroelectronics.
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
#include "IIC.h"
#include "MPU6050.h"
#include <stdlib.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

#define ACC_THRESHOLD 2000
#define KEY_SOUND_FREQ 1500
#define KEY_SOUND_TIME 50

int16_t m_AccDat[3];
uint8_t m_KeyAddFlag, m_KeyMinusFlag, m_KeyModeFlag;
uint8_t m_Mat1[8][8], m_Mat2[8][8];
uint8_t m_Mode = 0;
uint8_t m_FrameDelay = 66;
uint16_t m_FrameCounter;
int8_t m_DropDelay = 21;
int8_t m_BlinkDelay = 5;
int16_t m_Rotation = 0;
uint8_t i, j, ti, tj, num;
uint8_t m_Moved, m_Dropped;

const uint8_t dispCode[][8] = {
	{0x00, 0x38, 0x44, 0x42, 0x42, 0x22, 0x1c, 0x00}, // 0
	{0x00, 0x40, 0x60, 0x50, 0x0a, 0x04, 0x08, 0x00}, // 1
	{0x00, 0x30, 0x48, 0x48, 0x0a, 0x0c, 0x08, 0x00},
	{0x00, 0x30, 0x48, 0x4c, 0x12, 0x02, 0x0c, 0x00},
	{0x00, 0x40, 0x60, 0x54, 0x48, 0x54, 0x22, 0x00},
	{0x00, 0x10, 0x20, 0x4c, 0x32, 0x02, 0x0c, 0x00},
	{0x00, 0x30, 0x40, 0x4c, 0x32, 0x12, 0x0c, 0x00}, // 6
	{0x00, 0x10, 0x28, 0x48, 0x08, 0x04, 0x02, 0x00},
	{0x00, 0x30, 0x48, 0x4c, 0x32, 0x12, 0x0c, 0x00},
	{0x00, 0x30, 0x48, 0x4c, 0x32, 0x02, 0x0c, 0x00}, // 9
	{0x18, 0x24, 0x22, 0x91, 0x49, 0x26, 0x10, 0x08},
	{0x10, 0x08, 0x04, 0x82, 0x41, 0x20, 0x10, 0x08},
	{0x18, 0x24, 0x24, 0x89, 0x4a, 0x24, 0x10, 0x08},
	{0x18, 0x24, 0x26, 0x89, 0x41, 0x26, 0x10, 0x08}, // 13
	{0x10, 0x2a, 0x24, 0xaa, 0x51, 0x20, 0x10, 0x08}, // x
	{0x10, 0x20, 0x26, 0x99, 0x41, 0x26, 0x10, 0x08},
	{0x18, 0x20, 0x26, 0x99, 0x49, 0x26, 0x10, 0x08}, // 16
	{0x10, 0x28, 0x48, 0x88, 0x44, 0x22, 0x10, 0x08}, // 17
	{0x18, 0x24, 0x26, 0x99, 0x49, 0x26, 0x10, 0x08}, // 18
	{0x18, 0x24, 0x26, 0x99, 0x41, 0x26, 0x10, 0x08}, // 19
	{0x0c, 0x12, 0x11, 0x69, 0x96, 0x94, 0x18, 0x10}, // 20
	{0x00, 0x0c, 0x12, 0x32, 0x4c, 0x48, 0x30, 0x00}, // 21 �����
	{0x08, 0x10, 0x20, 0x50, 0x88, 0x04, 0x02, 0x00}, // 22 T
	{0x00, 0x0c, 0x12, 0x32, 0x42, 0x42, 0x3e, 0x00}, // 23 ����ͼ��(��)
	{0x00, 0x0c, 0x1e, 0x3e, 0x7e, 0x7e, 0x3e, 0x00}, // 24 ����ͼ��(��)
	{0x00, 0x06, 0x0a, 0x0c, 0x30, 0x51, 0x61, 0x06}, // 25 Ц������
	{0x00, 0x02, 0x06, 0x0c, 0x10, 0x31, 0x61, 0x06}, // 26 Ц������
};

void GetRotation()
{
	MPU6050AccRead(m_AccDat);
	if (m_AccDat[0] < -ACC_THRESHOLD)
		m_Rotation = 180;
	else if (m_AccDat[0] > ACC_THRESHOLD)
		m_Rotation = 0;
	else if (m_AccDat[1] > ACC_THRESHOLD)
		m_Rotation = 270;
	else if (m_AccDat[1] < -ACC_THRESHOLD)
		m_Rotation = 90;
	else if (m_AccDat[2] > ACC_THRESHOLD)
		m_Rotation = -1;
	else if (m_AccDat[2] < -ACC_THRESHOLD)
		m_Rotation = -1;
}

void Matrix_Fill(uint8_t M[8][8])
{
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			M[i][j] = 1;
		}
	}
}

void Matrix_Clear(uint8_t M[8][8])
{
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			M[i][j] = 0;
		}
	}
}

void Matrix_Rand(uint8_t M[8][8], uint8_t n)
{
	if (n <= 32)
	{
		Matrix_Clear(M);
		while (1)
		{
			i = rand() % 8;
			j = rand() % 8;
			if (M[i][j] == 0)
			{
				M[i][j] = 1;
				n--;
			}

			if (n == 0)
				break;
		}
	}
	else
	{
		Matrix_Fill(M);
		n = 64 - n;
		while (1)
		{
			i = rand() % 8;
			j = rand() % 8;
			if (M[i][j] == 1)
			{
				M[i][j] = 0;
				n--;
			}

			if (n == 0)
				break;
		}
	}
}

uint8_t Is_Matrix_Full(uint8_t M[8][8])
{
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			if (M[i][i] == 0)
				return 0;
		}
	}

	return 1;
}

uint8_t Is_Matrix_Empty(uint8_t M[8][8])
{
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			if (M[i][j] == 1)
				return 0;
		}
	}

	return 1;
}

uint8_t Matrix_CouterParticles(uint8_t M[8][8])
{
	uint8_t n = 0;
	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			if (M[i][j] == 1)
				n++;
		}
	}

	return n;
}

void TF(uint8_t i, uint8_t j, uint8_t *ti, uint8_t *tj)
{
	switch (m_Rotation)
	{
	case 0:
		*ti = i;
		*tj = j;
		break;
	case 90:
		*ti = 7 - j;
		*tj = i;
		break;
	case 180:
		*ti = 7 - i;
		*tj = 7 - j;
		break;
	case 270:
		*ti = j;
		*tj = 7 - i;
		break;
	}
}

uint8_t Can_GoLeft(uint8_t M[8][8], uint8_t i, uint8_t j)
{
	if (i >= 7)
		return 0;
	TF(i + 1, j, &ti, &tj);
	return !M[ti][tj];
}

uint8_t Can_GoRight(uint8_t M[8][8], uint8_t i, uint8_t j)
{
	if (j >= 7)
		return 0;
	TF(i, j + 1, &ti, &tj);
	return !M[ti][tj];
}

uint8_t Can_GoDown(uint8_t M[8][8], uint8_t i, uint8_t j)
{
	if (i >= 7 || j >= 7)
		return 0;
	TF(i + 1, j + 1, &ti, &tj);
	return !M[ti][tj];
}

uint8_t Can_GoLeftUp(uint8_t M[8][8], uint8_t i, uint8_t j) // ɳ���������
{
	if (i >= 7 || i <= 2 || j < 1)
		return 0;
	TF(i + 1, j - 1, &ti, &tj);
	if (M[ti][tj])
		return 0;
	TF(i - 1, j, &ti, &tj);
	if (!M[ti][tj])
		return 0;
	TF(i - 2, j, &ti, &tj);
	if (!M[ti][tj])
		return 0;
	return 1;
}

uint8_t Can_GoRightUp(uint8_t M[8][8], uint8_t i, uint8_t j) // ɳ���Ҳ�����
{
	if (j >= 7 || j <= 2 || i < 1)
		return 0;
	TF(i - 1, j + 1, &ti, &tj);
	if (M[ti][tj])
		return 0;
	TF(i, j - 1, &ti, &tj);
	if (!M[ti][tj])
		return 0;
	TF(i, j - 2, &ti, &tj);
	if (!M[ti][tj])
		return 0;
	return 1;
}

void GoLeft(uint8_t M[8][8], uint8_t i, uint8_t j)
{
	TF(i, j, &ti, &tj);
	M[ti][tj] = 0;
	TF(i + 1, j, &ti, &tj);
	M[ti][tj] = 1;
}

void GoRight(uint8_t M[8][8], uint8_t i, uint8_t j)
{
	TF(i, j, &ti, &tj);
	M[ti][tj] = 0;
	TF(i, j + 1, &ti, &tj);
	M[ti][tj] = 1;
}

void GoDown(uint8_t M[8][8], uint8_t i, uint8_t j)
{
	TF(i, j, &ti, &tj);
	M[ti][tj] = 0;
	TF(i + 1, j + 1, &ti, &tj);
	M[ti][tj] = 1;
}

void GoLeftUp(uint8_t M[8][8], uint8_t i, uint8_t j)
{
	TF(i, j, &ti, &tj);
	M[ti][tj] = 0;
	TF(i + 1, j - 1, &ti, &tj);
	M[ti][tj] = 1;
}

void GoRightUp(uint8_t M[8][8], uint8_t i, uint8_t j)
{
	TF(i, j, &ti, &tj);
	M[ti][tj] = 0;
	TF(i - 1, j + 1, &ti, &tj);
	M[ti][tj] = 1;
}

uint8_t Move_Particle(uint8_t M[8][8], uint8_t i, uint8_t j)
{
	uint8_t canGoLeft, canGoRight, canGoDown;

	TF(i, j, &ti, &tj);
	if (M[ti][tj] == 0)
		return 0;

	canGoDown = Can_GoDown(M, i, j);
	if (canGoDown)
	{
		GoDown(M, i, j);
		return 1;
	}

	canGoLeft = Can_GoLeft(M, i, j);
	canGoRight = Can_GoRight(M, i, j);

	if (canGoLeft && !canGoRight)
	{
		GoLeft(M, i, j);
	}
	else if (!canGoLeft && canGoRight)
	{
		GoRight(M, i, j);
	}
	else if (canGoLeft && canGoRight)
	{
		if (rand() % 2)
			GoLeft(M, i, j);
		else
			GoRight(M, i, j);
	}
	else if (Can_GoLeftUp(M, i, j))
	{
		if (rand() % 2)
			GoLeftUp(M, i, j);
	}
	else if (Can_GoRightUp(M, i, j))
	{
		if (rand() % 2)
			GoRightUp(M, i, j);
	}
	else
	{
		return 0;
	}

	return 1;
}

uint8_t Update_Matrix()
{
	uint8_t dir, x, y, moved = 0;

	if (m_Rotation != 0 && m_Rotation != 90 && m_Rotation != 180 && m_Rotation != 270)
		return 0;

	for (i = 0; i < 8; i++)
	{
		dir = rand() % 2;
		for (j = i; j < 8; j++)
		{
			x = dir ? 7 - j : 7 - j + i;
			y = dir ? 7 - j + i : 7 - j;
			if (Move_Particle(m_Mat1, x, y))
				moved = 1;
			if (Move_Particle(m_Mat2, x, y))
				moved = 1;
		}
		for (j = i; j < 8; j++)
		{
			x = dir ? 7 - j : 7 - j + i;
			y = dir ? 7 - j + i : 7 - j;
			if (Move_Particle(m_Mat1, y, x))
				moved = 1;
			if (Move_Particle(m_Mat2, y, x))
				moved = 1;
		}
	}

	//	dir = rand()%2;
	//	for(i=0;i<16;i++)
	//	{
	//		if(i<8)
	//		{
	//			for(j=0;j<i+1;j++)
	//			{
	//				x = dir ? 7-j : i-j;
	//				y = dir ? i-j : 7-j;
	//				if(Move_Particle(m_Mat1,x,y)) moved=1;
	//				if(Move_Particle(m_Mat2,x,y)) moved=1;
	//			}
	//		}
	//		else
	//		{
	//			for(j=i-8;j<8;j++)
	//			{
	//				x = dir ? 7-j : 7-j+i-8;
	//				y = dir ? 7-j+i-8 : 7-j;
	//				if(Move_Particle(m_Mat1,x,y)) moved=1;
	//				if(Move_Particle(m_Mat2,x,y)) moved=1;
	//			}
	//		}
	//	}

	return moved;
}

uint8_t Drop_Particle()
{
	if (m_Rotation == 0 && m_Mat1[7][7] == 1 && m_Mat2[0][0] == 0)
	{
		m_Mat1[7][7] = 0;
		m_Mat2[0][0] = 1;
		return 1;
	}
	else if (m_Rotation == 180 && m_Mat1[7][7] == 0 && m_Mat2[0][0] == 1)
	{
		m_Mat1[7][7] = 1;
		m_Mat2[0][0] = 0;
		return 1;
	}

	return 0;
}

void Matrix_DispNumberOrLetterByIdx(uint8_t M[8][8], uint8_t idx)
{
	uint8_t i, j;

	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			TF(i, j, &ti, &tj);
			M[ti][tj] = (dispCode[idx][i] & (0x01 << (7 - j))) > 0 ? 1 : 0;
		}
	}
}

void CloseEyes()
{
	if (m_Rotation == 0 || m_Rotation == 90)
	{
		Matrix_DispNumberOrLetterByIdx(m_Mat1, 26);
		Matrix_DispNumberOrLetterByIdx(m_Mat2, 23);
	}
	else
	{
		Matrix_DispNumberOrLetterByIdx(m_Mat2, 26);
		Matrix_DispNumberOrLetterByIdx(m_Mat1, 23);
	}
	MAX7219_ShowMatrix(m_Mat1, m_Mat2);
}

void OpenEyes()
{
	if (m_Rotation == 0 || m_Rotation == 90)
	{
		Matrix_DispNumberOrLetterByIdx(m_Mat1, 25);
		Matrix_DispNumberOrLetterByIdx(m_Mat2, 23);
	}
	else
	{
		Matrix_DispNumberOrLetterByIdx(m_Mat2, 25);
		Matrix_DispNumberOrLetterByIdx(m_Mat1, 23);
	}
	MAX7219_ShowMatrix(m_Mat1, m_Mat2);
}

void Blink()
{
	uint8_t i, t;
	uint16_t d;
	t = rand() % 2 + 1;
	for (i = 0; i < t; i++)
	{
		d = rand() % 50 + 200;
		CloseEyes();
		LL_mDelay(d);
		OpenEyes();
		LL_mDelay(100);
	}
}

void Beep(uint16_t frq, uint16_t ms)
{
	float xy;
	xy = 64000000.0 / frq;
	uint16_t x = xy / 65535;
	uint16_t y = xy / (x + 1);

	LL_TIM_SetPrescaler(TIM3, x);
	LL_TIM_SetAutoReload(TIM3, y - 1);
	LL_TIM_OC_SetCompareCH3(TIM3, y / 2);
	LL_TIM_CC_EnableChannel(TIM3, LL_TIM_CHANNEL_CH3);
	LL_TIM_EnableCounter(TIM3);
	LL_mDelay(ms);
	LL_TIM_CC_DisableChannel(TIM3, LL_TIM_CHANNEL_CH3);
	LL_TIM_DisableCounter(TIM3);
}

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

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
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  /* SysTick_IRQn interrupt configuration */
  NVIC_SetPriority(SysTick_IRQn, 3);

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_TIM14_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */

	Beep(KEY_SOUND_FREQ, KEY_SOUND_TIME);

	LL_mDelay(200);

	MAX7219_Init();

	Matrix_DispNumberOrLetterByIdx(m_Mat1, 25);
	Matrix_DispNumberOrLetterByIdx(m_Mat2, 23);
	MAX7219_ShowMatrix(m_Mat1, m_Mat2);

	MPU6050_initialize();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1)
	{
		if (m_KeyModeFlag)
		{
			Beep(KEY_SOUND_FREQ, KEY_SOUND_TIME);
			m_Mode++;
			if (m_Mode > 2)
				m_Mode = 0;

			if (m_Mode == 0)
			{
				Matrix_DispNumberOrLetterByIdx(m_Mat1, m_DropDelay);
				Matrix_DispNumberOrLetterByIdx(m_Mat2, 22); // T
			}
			else if (m_Mode == 1)
			{
				Matrix_Fill(m_Mat1);
				m_Mat1[0][0] = 0;
				m_Mat1[0][1] = 0;
				m_Mat1[1][0] = 0;
				m_Mat1[1][1] = 0;
				Matrix_Clear(m_Mat2);
				MAX7219_ShowMatrix(m_Mat1, m_Mat2);
				Beep(1046, 100);
				Beep(1175, 100);
				Beep(1318, 100);
				m_FrameCounter = 0xFFFF;
			}

			m_KeyModeFlag = 0;
		}
		else if (m_KeyAddFlag)
		{
			Beep(KEY_SOUND_FREQ, KEY_SOUND_TIME);
			if (m_Mode == 1 || m_Mode == 2)
			{
				MAX7219_IntensityAdd();
			}
			else if (m_Mode == 0)
			{
				m_DropDelay++;
				if (m_DropDelay > 21)
					m_DropDelay = 0;
			}
			m_KeyAddFlag = 0;
		}
		else if (m_KeyMinusFlag)
		{
			Beep(KEY_SOUND_FREQ, KEY_SOUND_TIME);
			if (m_Mode == 1 || m_Mode == 2)
			{
				MAX7219_IntensityMinus();
			}
			else if (m_Mode == 0)
			{
				m_DropDelay--;
				if (m_DropDelay < 0)
					m_DropDelay = 21;
			}
			m_KeyMinusFlag = 0;
		}

		GetRotation();

		if (m_Mode == 0)
		{
			Matrix_DispNumberOrLetterByIdx(m_Mat1, m_DropDelay);
			Matrix_DispNumberOrLetterByIdx(m_Mat2, 22); // T
		}
		else if (m_Mode == 1) // ©ɳģʽ
		{
			m_Moved = Update_Matrix();

			if (m_FrameCounter >= 1000 / m_FrameDelay * m_DropDelay || (m_DropDelay == 21 && m_FrameCounter >= 1000 / m_FrameDelay))
			{
				m_Dropped = Drop_Particle();
				if (m_Dropped)
					m_FrameCounter = 0;
			}

			if (m_DropDelay == 21 && m_Moved == 0 && m_Dropped == 0) // ©ɳѭ��
			{
				if (Is_Matrix_Empty(m_Mat1) && m_Rotation == 0)
				{
					Matrix_Fill(m_Mat1);
					m_Mat1[0][0] = 0;
					m_Mat1[0][1] = 0;
					m_Mat1[1][0] = 0;
					m_Mat1[1][1] = 0;
					Matrix_Clear(m_Mat2);
				}
				else if (Is_Matrix_Empty(m_Mat2) && m_Rotation == 180)
				{
					Matrix_Fill(m_Mat2);
					m_Mat2[0][0] = 0;
					m_Mat2[0][1] = 0;
					m_Mat2[1][0] = 0;
					m_Mat2[1][1] = 0;
					Matrix_Clear(m_Mat1);
				}
			}
			else if (m_Moved == 0 && m_Dropped == 0 && (m_Rotation == 0 || m_Rotation == 180)) // ©ɳ�������л���ģʽ2
			{
				Beep(1318, 100);
				Beep(1175, 100);
				Beep(1046, 100);
				m_FrameCounter = 0;
				m_Mode = 2;
			}
		}
		else if (m_Mode == 2) // ����գ�۶���
		{
			if (m_FrameCounter >= 1000 / m_FrameDelay * m_BlinkDelay)
			{
				Blink();
				m_BlinkDelay = rand() % 5 + 5;
				m_FrameCounter = 0;
			}
			else
				OpenEyes();
		}

		MAX7219_ShowMatrix(m_Mat1, m_Mat2);
		LL_mDelay(m_FrameDelay);
		m_FrameCounter++;

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	}
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_2);
  while(LL_FLASH_GetLatency() != LL_FLASH_LATENCY_2)
  {
  }

  /* HSI configuration and activation */
  LL_RCC_HSI_Enable();
  while(LL_RCC_HSI_IsReady() != 1)
  {
  }

  /* Main PLL configuration and activation */
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI, LL_RCC_PLLM_DIV_1, 8, LL_RCC_PLLR_DIV_2);
  LL_RCC_PLL_Enable();
  LL_RCC_PLL_EnableDomain_SYS();
  while(LL_RCC_PLL_IsReady() != 1)
  {
  }

  /* Set AHB prescaler*/
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);

  /* Sysclk activation on the main PLL */
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL)
  {
  }

  /* Set APB1 prescaler*/
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);

  LL_Init1msTick(64000000);

  /* Update CMSIS variable (which can be updated also through SystemCoreClockUpdate function) */
  LL_SetSystemCoreClock(64000000);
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

#ifdef  USE_FULL_ASSERT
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
