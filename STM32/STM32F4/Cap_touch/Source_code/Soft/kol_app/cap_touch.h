
#ifndef __CAP_TOUCH__
#define __CAP_TOUCH__

#include "main.h"
#include "tim.h"
#include "usart.h"
#include "math.h"
#include "LED_circle.h"

uint8_t TPAD_Init(void);
void TPAD_Scan(uint8_t mode);

#endif /* __CAP_TOUCH__ */
