/*---------------------------------------------------------------------*/
/* --- STC MCU Limited ------------------------------------------------*/
/* --- STC 1T Series MCU Demo Programme -------------------------------*/
/* --- Mobile: (86)13922805190 ----------------------------------------*/
/* --- Fax: 86-0513-55012956,55012947,55012969 ------------------------*/
/* --- Tel: 86-0513-55012928,55012929,55012966 ------------------------*/
/* --- Web: www.STCMCU.com --------------------------------------------*/
/* --- Web: www.STCMCUDATA.com  ---------------------------------------*/
/* --- QQ:  800003751 -------------------------------------------------*/
/* 如果要在程序中使用此代码,请在程序中注明使用了STC的资料及程序            */
/*---------------------------------------------------------------------*/

#ifndef __CONFIG_H_
#define __CONFIG_H_

/*********************************************************/
// CRC
// #define MAIN_Fosc 5529600L	// 5.5296MHz
// #define MAIN_Fosc 11059200L // 11.0592MHz
// #define MAIN_Fosc 12000000L // 12MHz
// #define MAIN_Fosc 22118400L // 22.1184MHz
// #define MAIN_Fosc 24000000L // 24MHz
#define MAIN_Fosc 30000000L // 30MHz
// #define MAIN_Fosc 35000000L // 35MHz

// #define STC8Hxx
#define STC8Gxx

/*********************************************************/
#include "STC8xxxx.H"

/*********************************************************/
// GPIO_P3
#define TX_GPIO_Pin GPIO_Pin_1
#define RX_GPIO_Pin GPIO_Pin_0

sbit KEY1_PIN = P3 ^ 3;
sbit KEY2_PIN = P3 ^ 2;
#define K1_GPIO_Pin GPIO_Pin_3
#define K2_GPIO_Pin GPIO_Pin_2

// GPIO_P5
sbit WS2812_PIN = P5 ^ 1;
#define WS2812_GPIO_Pin GPIO_Pin_1

/*********************************************************/
// EEPROM
#define EEPROM_Max_Length 100

/*********************************************************/

void GPIO_config(void);
void UART_config(void);

#endif
