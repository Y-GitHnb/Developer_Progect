#ifndef __MAX7219_H
#define __MAX7219_H

#include "main.h"

#define MAX7219_NUM 1 // number

#define MAX7219_SPI hspi1

extern uint8_t max7219_bright;

// 定义MAX7219寄存器地址
#define NO_OP_Registe 0x00 // No Op
#define DIG0_Registe 0x01  // Digit 0
#define DIG1_Registe 0x02  // Digit 1
#define DIG2_Registe 0x03  // Digit 2
#define DIG3_Registe 0x04  // Digit 3
#define DIG4_Registe 0x05  // Digit 4
#define DIG5_Registe 0x06  // Digit 5
#define DIG6_Registe 0x07  // Digit 6
#define DIG7_Registe 0x08  // Digit 7
#define DECODE_MODE 0x09   // 译码模式
#define INTENSITY 0x0A	   // 亮度
#define SCAN_LIMIT 0x0B	   // 扫描界限
#define SHUTDOWN 0x0C	   // 关闭模式
#define DISPLAY_TEST 0x0F  // 显示测试

#define SPI1_NSS2(N) HAL_GPIO_WritePin(SPI1_NSS1_GPIO_Port, SPI1_NSS1_Pin, N == 1 ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define SPI1_NSS1(N) HAL_GPIO_WritePin(SPI1_NSS2_GPIO_Port, SPI1_NSS2_Pin, N == 1 ? GPIO_PIN_SET : GPIO_PIN_RESET)

void MAX7219_Init(void);
void Write_Max7219_Data1(uint8_t address, uint8_t data);
void Write_Max7219_Data2(uint8_t address, uint8_t data);
void Write_Max7219_Bright(uint8_t chage_bright);

#endif
