#ifndef __WS2812_H
#define __WS2812_H

#include "main.h"

#define TIM_WS2812 htim3
#define TIM_CHANNEL_WS2812 TIM_CHANNEL_1

#define ONE_PULSE 60   // 1 (ARR / 3 * 2)
#define ZERO_PULSE 30  // 0 (ARR / 3 * 1)
#define RESET_PULSE 80 // greater than 40

void WS2812_Init(void);

void WS2812_red(void);
void WS2812_green(void);
void WS2812_black(void);
void WS2812_blue(void);

void WS2812_example(void);
void WS2812_example_all(void);
void WS2812_example_allCor(void);
void WS2812_change(void);

#endif /* __WS2812_H */
