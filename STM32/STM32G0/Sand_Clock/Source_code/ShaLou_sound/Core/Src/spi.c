/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    spi.c
 * @brief   This file provides code for the configuration
 *          of the SPI instances.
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
#include "spi.h"

/* USER CODE BEGIN 0 */

#define MAX7219_CS1_0 LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_11)
#define MAX7219_CS1_1 LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_11)

#define MAX7219_CS2_0 LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_4)
#define MAX7219_CS2_1 LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_4)

uint8_t m_Intensity = 1; // LED����

uint8_t SPI1_ReadWriteByte(uint8_t TxData)
{
	uint8_t retry = 0;
	while (LL_SPI_IsActiveFlag_TXE(SPI1) == RESET) // ���ָ����SPI��־λ�������:���ͻ���ձ�־λ
	{
		retry++;
		if (retry > 200)
			return 0;
	}
	LL_SPI_TransmitData8(SPI1, TxData); // ͨ������SPIx����һ������
	retry = 0;

	while (LL_SPI_IsActiveFlag_RXNE(SPI1) == RESET) // ���ָ����SPI��־λ�������:���ܻ���ǿձ�־λ
	{
		retry++;
		if (retry > 200)
			return 0;
	}
	return LL_SPI_ReceiveData8(SPI1); // ����ͨ��SPIx������յ�����
}

void MAX7219_Write1(uint8_t addr, uint8_t dat)
{
	MAX7219_CS1_0;
	SPI1_ReadWriteByte(addr);
	SPI1_ReadWriteByte(dat);
	MAX7219_CS1_1;
}

void MAX7219_Write2(uint8_t addr, uint8_t dat)
{
	MAX7219_CS2_0;
	SPI1_ReadWriteByte(addr);
	SPI1_ReadWriteByte(dat);
	MAX7219_CS2_1;
}

void MAX7219_Init(void)
{
	LL_SPI_Enable(SPI1);

	MAX7219_Write1(0x09, 0x00);		   // ���뷽ʽ��BCD��
	MAX7219_Write1(0x0a, m_Intensity); // ����
	MAX7219_Write1(0x0b, 0x07);		   // ɨ����ޣ�8���������ʾ
	MAX7219_Write1(0x0c, 0x01);		   // ����ģʽ��0����ͨģʽ��1
	MAX7219_Write1(0x0f, 0x00);		   // ��ʾ���ԣ�1�����Խ�����������ʾ��0

	MAX7219_Write2(0x09, 0x00);		   // ���뷽ʽ��BCD��
	MAX7219_Write2(0x0a, m_Intensity); // ����
	MAX7219_Write2(0x0b, 0x07);		   // ɨ����ޣ�8���������ʾ
	MAX7219_Write2(0x0c, 0x01);		   // ����ģʽ��0����ͨģʽ��1
	MAX7219_Write2(0x0f, 0x00);		   // ��ʾ���ԣ�1�����Խ�����������ʾ��0
}

void MAX7219_IntensityAdd(void)
{
	if (m_Intensity < 0x0F)
	{
		m_Intensity++;
		MAX7219_Write1(0x0a, m_Intensity);
		MAX7219_Write2(0x0a, m_Intensity);
	}
}

void MAX7219_IntensityMinus(void)
{
	if (m_Intensity > 0)
	{
		m_Intensity--;
		MAX7219_Write1(0x0a, m_Intensity);
		MAX7219_Write2(0x0a, m_Intensity);
	}
}

void MAX7219_ShowMatrix(uint8_t M1[8][8], uint8_t M2[8][8])
{
	uint8_t i, dat;
	for (i = 0; i < 8; i++)
	{
		dat = (M1[i][0] << 6) | (M1[i][1] << 5) | (M1[i][2] << 4) | (M1[i][3] << 3) | (M1[i][4] << 2) | (M1[i][5] << 1) | (M1[i][6] << 0) | (M1[i][7] << 7);
		MAX7219_Write1(i + 1, dat);
	}

	for (i = 0; i < 8; i++)
	{
		dat = (M2[i][0] << 6) | (M2[i][1] << 5) | (M2[i][2] << 4) | (M2[i][3] << 3) | (M2[i][4] << 2) | (M2[i][5] << 1) | (M2[i][6] << 0) | (M2[i][7] << 7);
		MAX7219_Write2(i + 1, dat);
	}
}

/* USER CODE END 0 */

/* SPI1 init function */
void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  LL_SPI_InitTypeDef SPI_InitStruct = {0};

  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Peripheral clock enable */
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SPI1);

  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
  /**SPI1 GPIO Configuration
  PA5   ------> SPI1_SCK
  PA6   ------> SPI1_MISO
  PA7   ------> SPI1_MOSI
  */
  GPIO_InitStruct.Pin = LL_GPIO_PIN_5;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_0;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LL_GPIO_PIN_6;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_0;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LL_GPIO_PIN_7;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_0;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  SPI_InitStruct.TransferDirection = LL_SPI_FULL_DUPLEX;
  SPI_InitStruct.Mode = LL_SPI_MODE_MASTER;
  SPI_InitStruct.DataWidth = LL_SPI_DATAWIDTH_8BIT;
  SPI_InitStruct.ClockPolarity = LL_SPI_POLARITY_LOW;
  SPI_InitStruct.ClockPhase = LL_SPI_PHASE_1EDGE;
  SPI_InitStruct.NSS = LL_SPI_NSS_SOFT;
  SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV8;
  SPI_InitStruct.BitOrder = LL_SPI_MSB_FIRST;
  SPI_InitStruct.CRCCalculation = LL_SPI_CRCCALCULATION_DISABLE;
  SPI_InitStruct.CRCPoly = 7;
  LL_SPI_Init(SPI1, &SPI_InitStruct);
  LL_SPI_SetStandard(SPI1, LL_SPI_PROTOCOL_MOTOROLA);
  LL_SPI_EnableNSSPulseMgt(SPI1);
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
