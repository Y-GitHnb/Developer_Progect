#ifndef __BEEP_H
#define __BEEP_H

#include "main.h"

#define BEEP_TIM htim3
#define BEEP_TIM_CHANNEL TIM_CHANNEL_3

#define BELL_PWM_FREQ 2000000 // CCR¼Ä´æÆ÷

#define SOUND_FREQ 2000
#define SOUND_TIME 50

void beep_on(uint16_t freq, uint32_t beep_time);

#endif
