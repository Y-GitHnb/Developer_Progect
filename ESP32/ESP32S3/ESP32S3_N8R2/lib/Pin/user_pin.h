#ifndef __USER_PIN_H
#define __USER_PIN_H

#include <Arduino.h>
#include <FastLED.h>

// ---------- LED ---------- */
#define SYS_LED 48

#define NUM_LEDS 1
typedef enum
{
	WS2812_COLOR_BLACK = CRGB::HTMLColorCode::Black,
	WS2812_COLOR_AQUA = CRGB::HTMLColorCode::Aqua,
	WS2812_COLOR_RED = CRGB::HTMLColorCode::Red,
	WS2812_COLOR_GREEN = CRGB::HTMLColorCode::Green,
	WS2812_COLOR_BLUE = CRGB::HTMLColorCode::Blue,
	WS2812_COLOR_YELLOW = CRGB::HTMLColorCode::Yellow,
	WS2812_COLOR_PURPLE = CRGB::HTMLColorCode::Purple,
	WS2812_COLOR_CYAN = CRGB::HTMLColorCode::Cyan,
	WS2812_COLOR_WHITE = CRGB::HTMLColorCode::White,
} WS2812_COLOR;

// ---------- matrix key 4*5 ---------- */
#define KEY_Line1 14
#define KEY_Line2 13
#define KEY_Line3 12
#define KEY_Line4 11
#define KEY_Line5 10

#define KEY_List1 8
#define KEY_List2 3
#define KEY_List3 46
#define KEY_List4 9

#define MATRIX_KEY_DELAY_MS 20 // 消抖 ms

enum KEY_MENU
{
	KEY_NONE,

	KEY_F1,
	KEY_F2,
	KEY_F3, // # 1
	KEY_F4, // * 密码删除

	KEY_1,	// 1
	KEY_2,	// 2
	KEY_3,	// 3
	KEY_UP, // 上选择

	KEY_4,	  // 4
	KEY_5,	  // 5
	KEY_6,	  // 6
	KEY_DOWN, // 下选择

	KEY_7,	 // 7
	KEY_8,	 // 8
	KEY_9,	 // 9
	KEY_ESC, // 页面返回

	KEY_LEFT,
	KEY_0, // 0
	KEY_RIGHT,
	KEY_ENT // 选项确认 + 密码确认
};

// ---------- UART ---------- */
// #define U0TXD 43
// #define U0RXD 44
#define U1TXD 17
#define U1RXD 18

// ---------- Batter ---------- */
#define ADC_BATTER 1
#define ADC_RESOLUTION 12

// ---------- TFTLCD ---------- */
// #define TFT_MISO  8
// #define TFT_MOSI  7
// #define TFT_SCLK  15
// #define TFT_CS    4 // Chip select control pin
// #define TFT_DC    6 // Data Command control pin
// #define TFT_RST   5 // Reset pin (could connect to RST pin)
// #define TFT_BL    16 // LED back-light

void user_pinInit(void);

void show_led_color(WS2812_COLOR color);
uint8_t read_matrix_key_can(void);

#endif // __USER_PIN_H
