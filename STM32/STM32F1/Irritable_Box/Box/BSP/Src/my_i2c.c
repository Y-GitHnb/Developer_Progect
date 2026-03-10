#include "my_i2c.h"

I2C_Struct i2c1 = {0};
I2C_Struct i2c2 = {0};

/* ********************************************************************************************************** */

#ifdef HEADWARE_I2C

#define I2C_TIMEOUT HAL_MAX_DELAY

HAL_StatusTypeDef I2C_Master_Transmit(I2C_HandleTypeDef *hi2c, uint8_t slaveAddr, uint8_t *pBuffer, uint16_t bufferLen)
{
	return HAL_I2C_Master_Transmit(hi2c, slaveAddr << 1 | 0x00, pBuffer, bufferLen, I2C_TIMEOUT);
}

HAL_StatusTypeDef I2C_Master_Receive(I2C_HandleTypeDef *hi2c, uint8_t slaveAddr, uint8_t *pBuffer, uint16_t bufferLen)
{
	return HAL_I2C_Master_Receive(hi2c, slaveAddr << 1 | 0x01, pBuffer, bufferLen, I2C_TIMEOUT);
}

HAL_StatusTypeDef I2C_Slave_Transmit(I2C_HandleTypeDef *hi2c, uint8_t *pBuffer, uint16_t bufferLen)
{
	return HAL_I2C_Slave_Transmit(hi2c, pBuffer, bufferLen, I2C_TIMEOUT);
}

HAL_StatusTypeDef I2C_Slave_Receive(I2C_HandleTypeDef *hi2c, uint8_t *pBuffer, uint16_t bufferLen)
{
	return HAL_I2C_Slave_Receive(hi2c, pBuffer, bufferLen, I2C_TIMEOUT);
}

HAL_StatusTypeDef I2C_Mem_Write(I2C_HandleTypeDef *hi2c, uint8_t slaveAddr, uint16_t MemAddress, uint16_t MemAddSize, uint8_t *pBuffer, uint16_t bufferLen)
{
	return HAL_I2C_Mem_Write(hi2c, slaveAddr << 1 | 0x00, MemAddress, MemAddSize, pBuffer, bufferLen, I2C_TIMEOUT);
}

HAL_StatusTypeDef I2C_Mem_Read(I2C_HandleTypeDef *hi2c, uint8_t slaveAddr, uint16_t MemAddress, uint16_t MemAddSize, uint8_t *pBuffer, uint16_t bufferLen)
{
	return HAL_I2C_Mem_Read(hi2c, slaveAddr << 1 | 0x01, MemAddress, MemAddSize, pBuffer, bufferLen, I2C_TIMEOUT);
}

#endif

/* ********************************************************************************************************** */

#ifdef SOFT_I2C

/* ------------------------------------ DEAL ----------------------------------------- */

/**
 * @brief       初始化IIC
 * @param       无
 * @retval      无
 */
void I2C_SOFT_Init(void)
{
	// SOFT -> SCL = GPIO_MODE_OUTPUT_PP; GPIO_PULLUP; GPIO_SPEED_FREQ_VERY_HIGH;
	// SOFT -> SDA = GPIO_MODE_OUTPUT_OD; GPIO_PULLUP; GPIO_SPEED_FREQ_VERY_HIGH;
}

/**
 * @brief       IIC延时函数,用于控制IIC读写速度
 * @param       无
 * @retval      无
 */
static void I2C_SOFT_Delay(void)
{
	delay_us(5); /* 2us的延时, 读写速度在250Khz以内 */
}

/**
 * @brief       产生IIC起始信号
 * @param       无
 * @retval      无
 */
void I2C_SOFT_Start(enum I2C_SOFT_TypeDef i2c)
{
#ifdef SOFT_I2C1
	if (i2c == si2c1)
	{
		IIC1_SDA(1);
		IIC1_SCL(1);
		I2C_SOFT_Delay();
		IIC1_SDA(0);
		I2C_SOFT_Delay();
		IIC1_SCL(0);
		I2C_SOFT_Delay();
	}
#endif

#ifdef SOFT_I2C2
	if (i2c == si2c2)
	{
		IIC2_SDA(1);
		IIC2_SCL(1);
		I2C_SOFT_Delay();
		IIC2_SDA(0);
		I2C_SOFT_Delay();
		IIC2_SCL(0);
		I2C_SOFT_Delay();
	}
#endif
}

/**
 * @brief       产生IIC停止信号
 * @param       无
 * @retval      无
 */
void I2C_SOFT_Stop(enum I2C_SOFT_TypeDef i2c)
{
#ifdef SOFT_I2C1
	if (i2c == si2c1)
	{
		IIC1_SDA(0);
		I2C_SOFT_Delay();
		IIC1_SCL(1);
		I2C_SOFT_Delay();
		IIC1_SDA(1);
		I2C_SOFT_Delay();
	}
#endif

#ifdef SOFT_I2C2
	if (i2c == si2c2)
	{
		IIC2_SDA(0);
		I2C_SOFT_Delay();
		IIC2_SCL(1);
		I2C_SOFT_Delay();
		IIC2_SDA(1);
		I2C_SOFT_Delay();
	}
#endif
}

/**
 * @brief       等待应答信号到来
 * @param       无
 * @retval      1，接收应答失败
 *              0，接收应答成功
 */
uint8_t I2C_SOFT_Wait_Ack(enum I2C_SOFT_TypeDef i2c)
{
	uint8_t waittime = 0;
	uint8_t rack = 0;

#ifdef SOFT_I2C1
	if (i2c == si2c1)
	{
		IIC1_SDA(1);
		I2C_SOFT_Delay();
		IIC1_SCL(1);
		I2C_SOFT_Delay();

		while (IIC1_READ_SDA)
		{
			waittime++;

			if (waittime > 250)
			{
				rack = 1;
				break;
			}
		}

		IIC1_SCL(0);
		I2C_SOFT_Delay();
	}
#endif

#ifdef SOFT_I2C2
	if (i2c == si2c2)
	{
		IIC2_SDA(1);
		I2C_SOFT_Delay();
		IIC2_SCL(1);
		I2C_SOFT_Delay();

		while (IIC2_READ_SDA)
		{
			waittime++;

			if (waittime > 250)
			{
				rack = 1;
				break;
			}
		}

		IIC2_SCL(0);
		I2C_SOFT_Delay();
	}
#endif

	return rack;
}

/**
 * @brief       产生ACK应答
 * @param       无
 * @retval      无
 */
void I2C_SOFT_Ack(enum I2C_SOFT_TypeDef i2c)
{
#ifdef SOFT_I2C1
	if (i2c == si2c1)
	{
		IIC1_SDA(0);
		I2C_SOFT_Delay();
		IIC1_SCL(1);
		I2C_SOFT_Delay();
		IIC1_SCL(0);
		I2C_SOFT_Delay();
		IIC1_SDA(1);
		I2C_SOFT_Delay();
	}
#endif

#ifdef SOFT_I2C2
	if (i2c == si2c2)
	{
		IIC2_SDA(0);
		I2C_SOFT_Delay();
		IIC2_SCL(1);
		I2C_SOFT_Delay();
		IIC2_SCL(0);
		I2C_SOFT_Delay();
		IIC2_SDA(1);
		I2C_SOFT_Delay();
	}
#endif
}

/**
 * @brief       不产生ACK应答
 * @param       无
 * @retval      无
 */
void I2C_SOFT_Nack(enum I2C_SOFT_TypeDef i2c)
{
#ifdef SOFT_I2C1
	if (i2c == si2c1)
	{
		IIC1_SDA(1);
		I2C_SOFT_Delay();
		IIC1_SCL(1);
		I2C_SOFT_Delay();
		IIC1_SCL(0);
		I2C_SOFT_Delay();
	}
#endif

#ifdef SOFT_I2C2
	if (i2c == si2c2)
	{
		IIC2_SDA(1);
		I2C_SOFT_Delay();
		IIC2_SCL(1);
		I2C_SOFT_Delay();
		IIC2_SCL(0);
		I2C_SOFT_Delay();
	}
#endif
}

/**
 * @brief       IIC发送一个字节
 * @param       data: 要发送的数据
 * @retval      无
 */
void I2C_SOFT_Send_Byte(enum I2C_SOFT_TypeDef i2c, uint8_t data)
{
	uint8_t t;

#ifdef SOFT_I2C1
	if (i2c == si2c1)
	{
		for (t = 0; t < 8; t++)
		{
			IIC1_SDA((data & 0x80) >> 7);
			I2C_SOFT_Delay();
			IIC1_SCL(1);
			I2C_SOFT_Delay();
			IIC1_SCL(0);
			data <<= 1;
		}
		IIC1_SDA(1);
	}
#endif

#ifdef SOFT_I2C2
	if (i2c == si2c2)
	{
		for (t = 0; t < 8; t++)
		{
			IIC2_SDA((data & 0x80) >> 7);
			I2C_SOFT_Delay();
			IIC2_SCL(1);
			I2C_SOFT_Delay();
			IIC2_SCL(0);
			data <<= 1;
		}
		IIC2_SDA(1);
	}
#endif
}

/**
 * @brief       IIC读取一个字节
 * @param       ack:  ack=1时，发送ack; ack=0时，发送nack
 * @retval      接收到的数据
 */
uint8_t I2C_SOFT_Read_Byte(enum I2C_SOFT_TypeDef i2c, uint8_t ack)
{
	uint8_t i, receive = 0;

#ifdef SOFT_I2C1
	if (i2c == si2c1)
	{
		for (i = 0; i < 8; i++)
		{
			receive <<= 1;
			IIC1_SCL(1);
			I2C_SOFT_Delay();

			if (IIC1_READ_SDA)
			{
				receive++;
			}

			IIC1_SCL(0);
			I2C_SOFT_Delay();
		}

		if (!ack)
		{
			I2C_SOFT_Nack(i2c);
		}
		else
		{
			I2C_SOFT_Ack(i2c);
		}
	}
#endif

#ifdef SOFT_I2C2
	if (i2c == si2c2)
	{
		for (i = 0; i < 8; i++)
		{
			receive <<= 1;
			IIC2_SCL(1);
			I2C_SOFT_Delay();

			if (IIC2_READ_SDA)
			{
				receive++;
			}

			IIC2_SCL(0);
			I2C_SOFT_Delay();
		}

		if (!ack)
		{
			I2C_SOFT_Nack(i2c);
		}
		else
		{
			I2C_SOFT_Ack(i2c);
		}
	}
#endif

	return receive;
}

/* ------------------------------------ USE ----------------------------------------- */

HAL_StatusTypeDef I2C_SOFT_Master_Transmit(enum I2C_SOFT_TypeDef si2c, uint8_t slaveAddr, uint8_t *pBuffer, uint16_t bufferLen)
{
	I2C_SOFT_Start(si2c);

	I2C_SOFT_Send_Byte(si2c, slaveAddr << 1 | 0x00);
	if (I2C_SOFT_Wait_Ack(si2c) != 0)
	{
		I2C_SOFT_Stop(si2c);
		return HAL_ERROR;
	}

	for (uint16_t i = 0; i < bufferLen; i++)
	{
		I2C_SOFT_Send_Byte(si2c, pBuffer[i]);

		if (I2C_SOFT_Wait_Ack(si2c) != 0)
		{
			I2C_SOFT_Stop(si2c);
			return HAL_ERROR;
		}
	}

	I2C_SOFT_Stop(si2c);

	return HAL_OK;
}

HAL_StatusTypeDef I2C_SOFT_Master_Receive(enum I2C_SOFT_TypeDef si2c, uint8_t slaveAddr, uint8_t *pBuffer, uint16_t bufferLen)
{
	I2C_SOFT_Start(si2c);

	I2C_SOFT_Send_Byte(si2c, slaveAddr << 1 | 0x01);
	if (I2C_SOFT_Wait_Ack(si2c) != 0)
	{
		I2C_SOFT_Stop(si2c);
		return HAL_ERROR;
	}

	for (uint16_t i = 0; i < bufferLen; i++)
	{
		if (i == bufferLen - 1)
		{
			pBuffer[i] = I2C_SOFT_Read_Byte(si2c, 0);
		}
		else
		{
			pBuffer[i] = I2C_SOFT_Read_Byte(si2c, 1);
		}
	}

	I2C_SOFT_Stop(si2c);

	return HAL_OK;
}

/**
 * @brief       检测是否收到起始信号
 * @retval      1：收到起始信号；0：未收到
 */
uint8_t I2C_Soft_Start_Detected(enum I2C_SOFT_TypeDef si2c)
{
#ifdef SOFT_I2C1
	if (si2c == si2c1)
	{
		static uint8_t last_sda1 = 1;
		uint8_t now_sda1 = IIC1_READ_SDA;

		if (IIC1_READ_SDA && last_sda1 == 1 && now_sda1 == 0)
		{
			last_sda1 = now_sda1;
			return 1;
		}

		last_sda1 = now_sda1;
	}
#endif

#ifdef SOFT_I2C2
	if (si2c == si2c2)
	{
		static uint8_t last_sda2 = 1;
		uint8_t now_sda2 = IIC2_READ_SDA;

		if (IIC2_READ_SDA && last_sda2 == 1 && now_sda2 == 0)
		{
			last_sda2 = now_sda2;
			return 1;
		}

		last_sda2 = now_sda2;
	}
#endif

	return 0;
}

/**
 * @brief       检测是否收到停止信号
 * @retval      1：收到停止信号；0：未收到
 */
uint8_t I2C_Soft_Stop_Detected(enum I2C_SOFT_TypeDef si2c)
{
#ifdef SOFT_I2C1
	if (si2c == si2c1)
	{
		static uint8_t last_sda1 = 0;
		uint8_t now_sda1 = IIC1_READ_SDA;

		if (!IIC1_READ_SDA && last_sda1 == 0 && now_sda1 == 1)
		{
			last_sda1 = now_sda1;
			return 1;
		}

		last_sda1 = now_sda1;
	}
#endif

#ifdef SOFT_I2C2
	if (si2c == si2c2)
	{
		static uint8_t last_sda2 = 0;
		uint8_t now_sda2 = IIC2_READ_SDA;

		if (!IIC2_READ_SDA && last_sda2 == 0 && now_sda2 == 1)
		{
			last_sda2 = now_sda2;
			return 1;
		}

		last_sda2 = now_sda2;
	}
#endif

	return 0;
}

HAL_StatusTypeDef I2C_SOFT_Slave_Transmit(enum I2C_SOFT_TypeDef si2c, uint8_t *pBuffer, uint16_t bufferLen)
{
	uint32_t Timeout = HAL_MAX_DELAY;
	uint32_t tickStart = HAL_GetTick();

	while (!I2C_Soft_Start_Detected(si2c))
	{
		if ((Timeout == 0U) || ((HAL_GetTick() - tickStart) > Timeout))
		{
			I2C_SOFT_Stop(si2c);
			return HAL_TIMEOUT;
		}
	}

	uint8_t addr = I2C_SOFT_Read_Byte(si2c, 0);
	if ((addr >> 1) & 0x7F != I2C_SOFT_SLAVE_ADDRESS)
	{
		I2C_SOFT_Nack(si2c);
		I2C_SOFT_Stop(si2c);
		return HAL_ERROR;
	}
	I2C_SOFT_Ack(si2c);

	for (uint16_t i = 0; i < bufferLen; i++)
	{
		I2C_SOFT_Send_Byte(si2c, pBuffer[i]);
		if (I2C_SOFT_Wait_Ack(si2c) != 0)
		{
			I2C_SOFT_Stop(si2c);
			return HAL_ERROR;
		}
	}

	while (!I2C_Soft_Stop_Detected(si2c))
	{
		if ((Timeout == 0U) || ((HAL_GetTick() - tickStart) > Timeout))
		{
			I2C_SOFT_Stop(si2c);
			return HAL_TIMEOUT;
		}
	}

	I2C_SOFT_Stop(si2c);

	return HAL_OK;
}

HAL_StatusTypeDef I2C_SOFT_Slave_Receive(enum I2C_SOFT_TypeDef si2c, uint8_t *pBuffer, uint16_t bufferLen)
{
	uint32_t Timeout = HAL_MAX_DELAY;
	uint32_t tickStart = HAL_GetTick();

	while (!I2C_Soft_Start_Detected(si2c))
	{
		if ((Timeout == 0U) || ((HAL_GetTick() - tickStart) > Timeout))
		{
			I2C_SOFT_Stop(si2c);
			return HAL_TIMEOUT;
		}
	}

	uint8_t addr = I2C_SOFT_Read_Byte(si2c, 0);
	if ((addr >> 1) & 0x7F != I2C_SOFT_SLAVE_ADDRESS)
	{
		I2C_SOFT_Nack(si2c);
		I2C_SOFT_Stop(si2c);
		return HAL_ERROR;
	}
	I2C_SOFT_Ack(si2c);

	for (uint16_t i = 0; i < bufferLen; i++)
	{
		pBuffer[i] = I2C_SOFT_Read_Byte(si2c, 1);

		if (I2C_Soft_Stop_Detected(si2c))
		{
			break;
		}
	}

	I2C_SOFT_Stop(si2c);

	return HAL_OK;
}

HAL_StatusTypeDef I2C_SOFT_Mem_Write(enum I2C_SOFT_TypeDef si2c, uint8_t slaveAddr, uint16_t memAddr, uint8_t memAddrSize, uint8_t *pBuffer, uint16_t bufferLen)
{
	I2C_SOFT_Start(si2c);

	I2C_SOFT_Send_Byte(si2c, (slaveAddr << 1) | 0x00);
	if (I2C_SOFT_Wait_Ack(si2c) != 0)
	{
		I2C_SOFT_Stop(si2c);
		return HAL_ERROR;
	}

	for (uint8_t i = memAddrSize; i > 0; i--)
	{
		I2C_SOFT_Send_Byte(si2c, (uint8_t)(memAddr >> (8 * (i - 1))));
		if (I2C_SOFT_Wait_Ack(si2c) != 0)
		{
			I2C_SOFT_Stop(si2c);
			return HAL_ERROR;
		}
	}

	for (uint16_t i = 0; i < bufferLen; i++)
	{
		I2C_SOFT_Send_Byte(si2c, pBuffer[i]);
		if (I2C_SOFT_Wait_Ack(si2c) != 0)
		{
			I2C_SOFT_Stop(si2c);
			return HAL_ERROR;
		}
	}

	I2C_SOFT_Stop(si2c);

	return HAL_OK;
}

HAL_StatusTypeDef I2C_SOFT_Mem_Read(enum I2C_SOFT_TypeDef si2c, uint8_t slaveAddr, uint16_t memAddr, uint8_t memAddrSize, uint8_t *pBuffer, uint16_t bufferLen)
{
	I2C_SOFT_Start(si2c);

	I2C_SOFT_Send_Byte(si2c, (slaveAddr << 1) | 0x00);
	if (I2C_SOFT_Wait_Ack(si2c) != 0)
	{
		I2C_SOFT_Stop(si2c);
		return HAL_ERROR;
	}

	for (uint8_t i = memAddrSize; i > 0; i--)
	{
		I2C_SOFT_Send_Byte(si2c, (uint8_t)(memAddr >> (8 * (i - 1))));
		if (I2C_SOFT_Wait_Ack(si2c) != 0)
		{
			I2C_SOFT_Stop(si2c);
			return HAL_ERROR;
		}
	}

	I2C_SOFT_Start(si2c);

	I2C_SOFT_Send_Byte(si2c, (slaveAddr << 1) | 0x01);
	if (I2C_SOFT_Wait_Ack(si2c) != 0)
	{
		I2C_SOFT_Stop(si2c);
		return HAL_ERROR;
	}

	for (uint16_t i = 0; i < bufferLen; i++)
	{
		if (i == bufferLen - 1)
		{
			pBuffer[i] = I2C_SOFT_Read_Byte(si2c, 0);
		}
		else
		{
			pBuffer[i] = I2C_SOFT_Read_Byte(si2c, 1);
		}
	}

	I2C_SOFT_Stop(si2c);

	return HAL_OK;
}

#endif
