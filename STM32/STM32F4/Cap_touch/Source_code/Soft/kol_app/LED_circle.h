
#ifndef __LED_CIRCLE__
#define __LED_CIRCLE__

#include "gpio.h"
#include "usart.h"

void LED_Circle_Flow(void);
void LED_Circle_Specific_ones(uint32_t control_data);
void LED_Circle_Specific_Degree(uint16_t degree);
void LED_Circle_All_On_Slow(void);
void LED_Circle_All_On_Fast(void);
void LED_Circle_All_Off_Fast();
void HC595_CLR(void);
void LED_Circle_All_On_Smooth(uint32_t Initial_DATA);
void LED_Circle_All_Off_Smooth_Degree(uint16_t Final_Degree);

#endif /* __LED_CIRCLE__ */
