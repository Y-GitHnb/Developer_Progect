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
#define KEY_Line1
#define KEY_Line2
#define KEY_Line3
#define KEY_Line4
#define KEY_Line5
#define KEY_List1
#define KEY_List2
#define KEY_List3
#define KEY_List4

#define KEY_SELECT 19
#define KEY_CONFIRM 20

// ---------- UART ---------- */
// #define U0TXD 43
// #define U0RXD 44
#define U1TXD 17
#define U1RXD 18

// ---------- TFTLCD ---------- */
// #define TFT_MISO  8
// #define TFT_MOSI  7
// #define TFT_SCLK  15
// #define TFT_CS    4 // Chip select control pin
// #define TFT_DC    6 // Data Command control pin
// #define TFT_RST   5 // Reset pin (could connect to RST pin)
// #define TFT_BL    16 // LED back-light

void user_pinInit(void);
void showColor(WS2812_COLOR color);

#endif // __USER_PIN_H
