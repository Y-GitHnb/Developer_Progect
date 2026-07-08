#include "user_pin.h"

static const uint8_t MATRIX_KEY_LINES[] = {
	KEY_Line1,
	KEY_Line2,
	KEY_Line3,
	KEY_Line4,
	KEY_Line5,
};

static const uint8_t MATRIX_KEY_LISTS[] = {
	KEY_List1,
	KEY_List2,
	KEY_List3,
	KEY_List4,
};

#define MATRIX_KEY_LINE (sizeof(MATRIX_KEY_LINES) / sizeof(MATRIX_KEY_LINES[0])) // 行数
#define MATRIX_KEY_LIST (sizeof(MATRIX_KEY_LISTS) / sizeof(MATRIX_KEY_LISTS[0])) // 列数

CRGB leds[NUM_LEDS];

/**
 * @brief 初始化引脚
 */
void user_pinInit(void)
{
	FastLED.addLeds<NEOPIXEL, SYS_LED>(leds, NUM_LEDS);
	FastLED.setBrightness(50);
	show_led_color(WS2812_COLOR_YELLOW);

	// 行 高输出
	for (uint8_t i = 0; i < MATRIX_KEY_LINE; i++)
	{
		pinMode(MATRIX_KEY_LINES[i], OUTPUT);
		digitalWrite(MATRIX_KEY_LINES[i], HIGH);
	}

	// 列 输入上拉
	for (uint8_t i = 0; i < MATRIX_KEY_LIST; i++)
		pinMode(MATRIX_KEY_LISTS[i], INPUT_PULLUP);

	pinMode(ADC_BATTER, INPUT);
	analogReadResolution(ADC_RESOLUTION);
	analogSetPinAttenuation(ADC_BATTER, ADC_11db);
}

/**
 * @brief 设置 WS2812 LED 的颜色
 * @param color 要显示的颜色枚举值
 */
void show_led_color(WS2812_COLOR color)
{
	leds[0] = color;
	FastLED.show();
	delay(10);
}

/**
 * @brief 读取矩阵按键的按下状态
 * @return uint8_t 按下的按键编号
 *
 * 扫描矩阵按键的行列，返回按下的按键编号
 */
static uint8_t read_matrix_key(void)
{
	// 行 拉高
	for (uint8_t line = 0; line < MATRIX_KEY_LINE; line++)
		digitalWrite(MATRIX_KEY_LINES[line], HIGH);

	// 扫描每一行，判断是否按下
	for (uint8_t line = 0; line < MATRIX_KEY_LINE; line++)
	{
		digitalWrite(MATRIX_KEY_LINES[line], LOW);
		delayMicroseconds(5);

		for (uint8_t list = 0; list < MATRIX_KEY_LIST; list++)
		{
			if (digitalRead(MATRIX_KEY_LISTS[list]) == LOW)
			{
				digitalWrite(MATRIX_KEY_LINES[line], HIGH); // 恢复行电平
				return line * MATRIX_KEY_LIST + list + 1;

				/* ---------------
				1	2	3	4
				5	6	7	8
				9	10	11	12
				13	14	15	16
				17	18	19	20
				--------------- */
			}
		}

		digitalWrite(MATRIX_KEY_LINES[line], HIGH);
	}

	return 0;
}

/**
 * @brief 读取矩阵按键的按下状态（防抖）
 * @return uint8_t 按下的按键编号，0 未按下
 */
uint8_t read_matrix_key_can(void)
{
	static uint8_t m_last_original_key = 0;		 // 上次按键状态
	static uint8_t m_key_state = 0;				 // 稳定状态
	static bool m_key_locked = false;			 // 锁定状态
	static unsigned long m_last_change_time = 0; // 上次按键状态变化时间

	uint8_t m_original_key = read_matrix_key(); // 当前原始按键

	unsigned long now = millis();

	if (m_original_key != m_last_original_key)
	{
		m_last_original_key = m_original_key;
		m_last_change_time = now;
	}

	if (now - m_last_change_time < MATRIX_KEY_DELAY_MS) // 小于延时时间
		return 0;

	if (m_original_key != m_key_state) // 键值变化
	{
		m_key_state = m_original_key;

		if (m_key_state == 0) // 取消锁定
		{
			m_key_locked = false;
			return 0;
		}

		if (!m_key_locked) // 不重复计算，松开再算按
		{
			m_key_locked = true;
			return m_key_state;
		}
	}

	if (m_key_state == 0)
		m_key_locked = false;

	return 0;
}
