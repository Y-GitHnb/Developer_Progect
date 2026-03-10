#ifndef __IIC_H
#define __IIC_H

#include "main.h"

////驱动接口，GPIO模拟IIC
// SCL-->PB8
// SDA-->PB9
#define SDA_IN()                         \
	{                                    \
		GPIOB->MODER &= ~(3 << (9 * 2)); \
		GPIOB->MODER |= 0 << 9 * 2;      \
	}
#define SDA_OUT()                        \
	{                                    \
		GPIOB->MODER &= ~(3 << (9 * 2)); \
		GPIOB->MODER |= 1 << 9 * 2;      \
	}

// IO操作函数
#define IIC_SCL_0 LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_8)
#define IIC_SCL_1 LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_8)
#define IIC_SDA_0 LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_9)
#define IIC_SDA_1 LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_9)
#define READ_SDA LL_GPIO_IsInputPinSet(GPIOB, LL_GPIO_PIN_9)

// IIC所有操作函数
void IIC_Init(void);					  // 初始化IIC的IO口
void IIC_Start(void);					  // 发送IIC开始信号
void IIC_Stop(void);					  // 发送IIC停止信号
void IIC_Send_Byte(uint8_t txd);		  // IIC发送一个字节
uint8_t IIC_Read_Byte(unsigned char ack); // IIC读取一个字节
uint8_t IIC_Wait_Ack(void);				  // IIC等待ACK信号
void IIC_Ack(void);						  // IIC发送ACK信号
void IIC_NAck(void);					  // IIC不发送ACK信号

void IIC_Write_One_Byte(uint8_t daddr, uint8_t addr, uint8_t data);
uint8_t IIC_Read_One_Byte(uint8_t daddr, uint8_t addr);
unsigned char I2C_Readkey(unsigned char I2C_Addr);

unsigned char I2C_ReadOneByte(unsigned char I2C_Addr, unsigned char addr);
unsigned char IICwriteByte(unsigned char dev, unsigned char reg, unsigned char data);
uint8_t IICwriteBytes(uint8_t dev, uint8_t reg, uint8_t length, uint8_t *data);
uint8_t IICwriteBits(uint8_t dev, uint8_t reg, uint8_t bitStart, uint8_t length, uint8_t data);
uint8_t IICwriteBit(uint8_t dev, uint8_t reg, uint8_t bitNum, uint8_t data);
uint8_t IICreadBytes(uint8_t dev, uint8_t reg, uint8_t length, uint8_t *data);

#endif

//------------------End of File----------------------------
