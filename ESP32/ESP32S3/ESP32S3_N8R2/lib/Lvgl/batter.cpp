#include "batter.h"

#include "../Pin/user_pin.h"
#include "../UI/ui.h"

static float g_batter_value = 0.0f;		// 当前电压
static uint8_t g_batter_percent = 0;	// 当前电量百分比
static unsigned long g_last_update = 0; // 上次电池电量时间戳

/**
 * @brief 读取电池电压
 *
 * 计算平均值 根据分压比得到实际电池电压
 * @return 电池电压值 (单位: V)
 */
static float ui_batter_read_voltage(void)
{
	uint32_t m_adc_sum = 0;

	for (uint8_t i = 0; i < BATTER_SAMPLE_COUNT; i++)
	{
		m_adc_sum += analogRead(ADC_BATTER);
		delay(1);
	}

	float m_adc_avg = (float)m_adc_sum / BATTER_SAMPLE_COUNT;						   // ADC 平均值
	float m_adc_voltage = (m_adc_avg / BATTER_ADC_MAX_VALUE) * BATTER_ADC_REF_VOLTAGE; // ADC 电压值

	return m_adc_voltage * BATTER_DIVIDER_RATIO; // 实际电池电压
}

/**
 * @brief 将电池电压转换为电量百分比
 * @param voltage 电池电压值 (单位: V)
 * @return 电量百分比 (0~100)
 */
static uint8_t ui_batter_voltage_to_percent(float voltage)
{
	if (voltage <= BATTER_EMPTY_VOLTAGE)
		return 0;

	if (voltage >= BATTER_FULL_VOLTAGE)
		return 100;

	return (uint8_t)((voltage - BATTER_EMPTY_VOLTAGE) /
					 (BATTER_FULL_VOLTAGE - BATTER_EMPTY_VOLTAGE) * 100.0f);
}

/**
 * @brief 电量显示
 * @param percent 电量百分比 (0~100)
 *
 * 根据电量百分比更新电量条的值，并根据不同电量区间设置电量条颜色
 * - 0~20% 红色
 * - 21~50% 黄色
 * - 51~100% 蓝色
 */
static void ui_batter_set_batter(uint8_t percent)
{
	if ((ui_LogInBar == NULL) || (ui_LogInBarText == NULL))
		return;

	if (percent > 100)
		percent = 100;

	lv_bar_set_value(ui_LogInBar, percent, LV_ANIM_ON); // 更新电量条的值

	char batter_text[4] = {0};
	snprintf(batter_text, sizeof(batter_text), "%u", percent); // 无符号整型
	lv_textarea_set_text(ui_LogInBarText, batter_text);		   // 同步更新电量数字

	if (percent <= 20)
		lv_obj_set_style_bg_color(ui_LogInBar, lv_color_hex(0xFF3B30), LV_PART_INDICATOR | LV_STATE_DEFAULT); // 红色
	else if (percent <= 50)
		lv_obj_set_style_bg_color(ui_LogInBar, lv_color_hex(0xFFCC00), LV_PART_INDICATOR | LV_STATE_DEFAULT); // 黄色
	else
		lv_obj_set_style_bg_color(ui_LogInBar, lv_color_hex(0x00AAFF), LV_PART_INDICATOR | LV_STATE_DEFAULT); // 蓝色
}

/* ---------------------------------- 接口 begin ----------------------------------------------- */

/**
 * @brief 更新电池状态
 *
 * 读取当前电池电压并计算电量百分比，然后更新 UI 显示
 */
void ui_batter_update(void)
{
	g_batter_value = ui_batter_read_voltage();
	g_batter_percent = ui_batter_voltage_to_percent(g_batter_value);
	ui_batter_set_batter(g_batter_percent);
}

/**
 * @brief 电池测量任务
 *
 * 定期读取电池电压并更新电量百分比，如果达到更新周期则刷新 UI 显示
 */
void ui_batter_task(void)
{
	unsigned long now = millis();

	if (now - g_last_update < BATTER_UPDATE_PERIOD_MS)
		return;
	g_last_update = now;

	ui_batter_update();
}

/**
 * @brief 获取当前电量百分比
 * @return 当前电量百分比 (0~100)
 */
uint8_t ui_batter_get_percent(void)
{
	return g_batter_percent;
}

/* ---------------------------------- 接口 end ----------------------------------------------- */
