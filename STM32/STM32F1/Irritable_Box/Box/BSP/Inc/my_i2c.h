#ifndef __MY_I2C_H
#define __MY_I2C_H

#include "main.h"

#define I2C_COUNT 100

typedef struct
{
	uint8_t tx_data[I2C_COUNT];
	uint8_t rx_data[I2C_COUNT];
} I2C_Struct;

extern I2C_Struct i2c1;
extern I2C_Struct i2c2;
extern I2C_Struct i2c3;

// #define HEADWARE_I2C
// #define SOFT_I2C

/* ********************************************************************************************************** */

#ifdef HEADWARE_I2C

#define I2C_HANDLE hi2c1
#define I2C_HARDWARE_SLAVE_ADDRESS 0x0A

HAL_StatusTypeDef I2C_Master_Transmit(I2C_HandleTypeDef *hi2c, uint8_t slaveAddr, uint8_t *pBuffer, uint16_t bufferLen);
HAL_StatusTypeDef I2C_Master_Receive(I2C_HandleTypeDef *hi2c, uint8_t slaveAddr, uint8_t *pBuffer, uint16_t bufferLen);
HAL_StatusTypeDef I2C_Slave_Transmit(I2C_HandleTypeDef *hi2c, uint8_t *pBuffer, uint16_t bufferLen);
HAL_StatusTypeDef I2C_Slave_Receive(I2C_HandleTypeDef *hi2c, uint8_t *pBuffer, uint16_t bufferLen);
HAL_StatusTypeDef I2C_Mem_Write(I2C_HandleTypeDef *hi2c, uint8_t slaveAddr, uint16_t MemAddress, uint16_t MemAddSize, uint8_t *pBuffer, uint16_t bufferLen);
HAL_StatusTypeDef I2C_Mem_Read(I2C_HandleTypeDef *hi2c, uint8_t slaveAddr, uint16_t MemAddress, uint16_t MemAddSize, uint8_t *pBuffer, uint16_t bufferLen);

#endif

/* ********************************************************************************************************** */

#ifdef SOFT_I2C

#define I2C_MEMADD_SIZE_8BIT 0x00000001U
#define I2C_MEMADD_SIZE_16BIT 0x00000010U

#define SOFT_I2C1
// #define SOFT_I2C2

/* IO Init */
#ifdef SOFT_I2C1
#define IIC1_SCL_GPIO_PORT SOFT_I2C1_SCL_GPIO_Port
#define IIC1_SCL_GPIO_PIN SOFT_I2C1_SCL_Pin
#define IIC1_SDA_GPIO_PORT SOFT_I2C1_SDA_GPIO_Port
#define IIC1_SDA_GPIO_PIN SOFT_I2C1_SDA_Pin

#define IIC1_SCL(x)                                                                                                                                            \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		x ? HAL_GPIO_WritePin(IIC1_SCL_GPIO_PORT, IIC1_SCL_GPIO_PIN, GPIO_PIN_SET) : HAL_GPIO_WritePin(IIC1_SCL_GPIO_PORT, IIC1_SCL_GPIO_PIN, GPIO_PIN_RESET); \
	} while (0) /* SCL */
#define IIC1_SDA(x)                                                                                                                                            \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		x ? HAL_GPIO_WritePin(IIC1_SDA_GPIO_PORT, IIC1_SDA_GPIO_PIN, GPIO_PIN_SET) : HAL_GPIO_WritePin(IIC1_SDA_GPIO_PORT, IIC1_SDA_GPIO_PIN, GPIO_PIN_RESET); \
	} while (0) /* SDA */
#define IIC1_READ_SDA HAL_GPIO_ReadPin(IIC1_SDA_GPIO_PORT, IIC1_SDA_GPIO_PIN)
#endif

#ifdef SOFT_I2C2
#define IIC2_SCL_GPIO_PORT SOFT_I2C2_SCL_GPIO_Port
#define IIC2_SCL_GPIO_PIN SOFT_I2C2_SCL_Pin
#define IIC2_SDA_GPIO_PORT SOFT_I2C2_SDA_GPIO_Port
#define IIC2_SDA_GPIO_PIN SOFT_I2C2_SDA_Pin

#define IIC2_SCL(x)                                                                                                                                            \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		x ? HAL_GPIO_WritePin(IIC2_SCL_GPIO_PORT, IIC2_SCL_GPIO_PIN, GPIO_PIN_SET) : HAL_GPIO_WritePin(IIC2_SCL_GPIO_PORT, IIC2_SCL_GPIO_PIN, GPIO_PIN_RESET); \
	} while (0) /* SCL */
#define IIC2_SDA(x)                                                                                                                                            \
	do                                                                                                                                                         \
	{                                                                                                                                                          \
		x ? HAL_GPIO_WritePin(IIC2_SDA_GPIO_PORT, IIC2_SDA_GPIO_PIN, GPIO_PIN_SET) : HAL_GPIO_WritePin(IIC2_SDA_GPIO_PORT, IIC2_SDA_GPIO_PIN, GPIO_PIN_RESET); \
	} while (0) /* SDA */
#define IIC2_READ_SDA HAL_GPIO_ReadPin(IIC2_SDA_GPIO_PORT, IIC2_SDA_GPIO_PIN)
#endif

enum I2C_SOFT_TypeDef
{
	si2c1 = 1,
	si2c2
};

#define I2C_SOFT_SLAVE_ADDRESS 0x0A

void I2C_SOFT_Init(void);
void I2C_SOFT_Start(enum I2C_SOFT_TypeDef i2c);
void I2C_SOFT_Stop(enum I2C_SOFT_TypeDef i2c);
uint8_t I2C_SOFT_Wait_Ack(enum I2C_SOFT_TypeDef i2c);
void I2C_SOFT_Ack(enum I2C_SOFT_TypeDef i2c);
void I2C_SOFT_Nack(enum I2C_SOFT_TypeDef i2c);
void I2C_SOFT_Send_Byte(enum I2C_SOFT_TypeDef i2c, uint8_t data);
uint8_t I2C_SOFT_Read_Byte(enum I2C_SOFT_TypeDef i2c, uint8_t ack);

HAL_StatusTypeDef I2C_SOFT_Master_Transmit(enum I2C_SOFT_TypeDef si2c, uint8_t slaveAddr, uint8_t *pBuffer, uint16_t bufferLen);
HAL_StatusTypeDef I2C_SOFT_Master_Receive(enum I2C_SOFT_TypeDef si2c, uint8_t slaveAddr, uint8_t *pBuffer, uint16_t bufferLen);
HAL_StatusTypeDef I2C_SOFT_Slave_Transmit(enum I2C_SOFT_TypeDef si2c, uint8_t *pBuffer, uint16_t bufferLen);
HAL_StatusTypeDef I2C_SOFT_Slave_Receive(enum I2C_SOFT_TypeDef si2c, uint8_t *pBuffer, uint16_t bufferLen);
HAL_StatusTypeDef I2C_SOFT_Mem_Write(enum I2C_SOFT_TypeDef si2c, uint8_t slaveAddr, uint16_t memAddr, uint8_t memAddrSize, uint8_t *pBuffer, uint16_t bufferLen);
HAL_StatusTypeDef I2C_SOFT_Mem_Read(enum I2C_SOFT_TypeDef si2c, uint8_t slaveAddr, uint16_t memAddr, uint8_t memAddrSize, uint8_t *pBuffer, uint16_t bufferLen);

#endif

#endif
