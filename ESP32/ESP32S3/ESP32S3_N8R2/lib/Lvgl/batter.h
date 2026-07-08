#ifndef _BATTER_H
#define _BATTER_H

#include <stdint.h>

#define BATTER_ADC_MAX_VALUE 4095.0f // ADC 最大值

#define BATTER_ADC_REF_VOLTAGE 3.3f // ADC 参考电压
#define BATTER_EMPTY_VOLTAGE 3.0f	// 电池空电压
#define BATTER_FULL_VOLTAGE 4.2f	// 电池满电压
#define BATTER_DIVIDER_RATIO 2.0f	// 分压比

#define BATTER_SAMPLE_COUNT 16 // ADC 采样次数

#define BATTER_UPDATE_PERIOD_MS 1000 * 60 // 电量更新周期 (单位: ms)

float ui_batter_read_voltage(void);
void ui_batter_init(void);
void ui_batter_set_batter(uint8_t percent);

void ui_batter_task(void);

uint8_t ui_batter_get_percent(void);

#endif
