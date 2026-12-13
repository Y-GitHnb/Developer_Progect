#include "myWs2812.h"

MyWS2812 myWs2812Class;

CRGB leds[NUM_LEDS];

void MyWS2812::init(void)
{
	FastLED.addLeds<NEOPIXEL, WS2812_PIN>(leds, NUM_LEDS);
	FastLED.setBrightness(150);

	leds[0] = CRGB::Red;
	FastLED.show();
	delay(500);

	leds[0] = CRGB::Green;
	FastLED.show();
	delay(500);

	leds[0] = CRGB::Yellow;
	FastLED.show();
	delay(500);

	leds[0] = CRGB::Black;
	FastLED.show();
	delay(500);
}

void MyWS2812::showColor(WS2812_COLOR color)
{
	leds[0] = color;
	FastLED.show();
	delay(20);
}

void MyWS2812::pollColor(void)
{
	static int m_mode = 0;

	switch (m_mode)
	{
	case 1:
		leds[0] = CRGB::Cyan3;
		break;
	case 2:
		leds[0] = CRGB::DeepPink3;
		break;
	case 3:
		leds[0] = CRGB::Gold2;
		break;
	case 4:
		leds[0] = CRGB::Yellow1;
		break;
	case 5:
		leds[0] = CRGB::Blue3;
		break;
	case 6:
		leds[0] = CRGB::Red;
		break;
	case 7:
		leds[0] = CRGB::MintCream;
		break;
	case 8:
		leds[0] = CRGB::LightSkyBlue;
		break;
	case 9:
		leds[0] = CRGB::OrangeRed;
		break;
	case 10:
		leds[0] = CRGB::AliceBlue;
		break;
	case 11:
		leds[0] = CRGB::Chocolate;
		break;
	case 12:
		leds[0] = CRGB::Aqua;
		break;
	case 13:
		leds[0] = CRGB::DarkCyan;
		break;
	case 14:
		leds[0] = CRGB::DarkOliveGreen;
		break;
	case 15:
		leds[0] = CRGB::DeepPink;
		break;
	case 16:
		leds[0] = CRGB::Gray;
		break;
	case 17:
		leds[0] = CRGB::Gray50;
		break;
	case 18:
		leds[0] = CRGB::Red3;
		break;
	case 19:
		leds[0] = CRGB::Green4;
		break;
	case 20:
		leds[0] = CRGB::Orange3;
		break;
	case 21:
		leds[0] = CRGB::Turquoise;
		break;
	case 22:
		leds[0] = CRGB::Seashell;
		break;
	case 23:
		leds[0] = CRGB::Plaid;
		break;
	case 24:
		leds[0] = CRGB::NavajoWhite;
		break;
	case 25:
		leds[0] = CRGB::MediumPurple;
		break;
	case 26:
		leds[0] = CRGB::LightSlateGrey;
		break;
	case 27:
		leds[0] = CRGB::LightCyan;
		break;
	case 28:
		leds[0] = CRGB::Khaki;
		break;
	case 29:
		leds[0] = CRGB::Fuchsia;
		break;
	case 30:
		leds[0] = CRGB::Coral;
		break;
	default:
		leds[0] = CRGB::Black;
		break;
	}

	if (m_mode > 31)
		m_mode = 1;
	else
		m_mode++;
	delay(20);
}
