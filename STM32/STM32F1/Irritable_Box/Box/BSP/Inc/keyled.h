#ifndef __KEYLED_H__
#define __KEYLED_H__

#include "main.h"

// KEY
typedef enum
{
	KEY_NONE = 0,
	KEY_UP,
	KEY0
} KEYS;

#ifdef SYS_KEY_UP_Pin
#define READ_KEY_UP() HAL_GPIO_ReadPin(SYS_KEY_UP_GPIO_Port, SYS_KEY_UP_Pin)
#endif

#ifdef SYS_KEY0_Pin
#define READ_KEY0() HAL_GPIO_ReadPin(SYS_KEY0_GPIO_Port, SYS_KEY0_Pin)
#endif

#define KEY_WAIT_ALWAYS 0

// LED
#ifdef SYS_LED0_Pin
#define LED0_Toggle() HAL_GPIO_TogglePin(SYS_LED0_GPIO_Port, SYS_LED0_Pin)
#define LED0_ON() HAL_GPIO_WritePin(SYS_LED0_GPIO_Port, SYS_LED0_Pin, GPIO_PIN_RESET)
#define LED0_OFF() HAL_GPIO_WritePin(SYS_LED0_GPIO_Port, SYS_LED0_Pin, GPIO_PIN_SET)
#endif

#ifdef SYS_LED1_Pin
#define LED1_Toggle() HAL_GPIO_TogglePin(SYS_LED1_GPIO_Port, SYS_LED1_Pin)
#define LED1_ON() HAL_GPIO_WritePin(SYS_LED1_GPIO_Port, SYS_LED1_Pin, GPIO_PIN_RESET)
#define LED1_OFF() HAL_GPIO_WritePin(SYS_LED1_GPIO_Port, SYS_LED1_Pin, GPIO_PIN_SET)
#endif

// BUZZER
#ifdef BUZZER_Pin
#define Buzzer_Toggle() HAL_GPIO_TogglePin(BUZZER_GPIO_Port, BUZZER_Pin)
#define Buzzer_ON() HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET)
#define Buzzer_OFF() HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET)
#endif

KEYS ScanPressedKey(uint32_t timeout);
void Keyled_Use(void);

#endif
