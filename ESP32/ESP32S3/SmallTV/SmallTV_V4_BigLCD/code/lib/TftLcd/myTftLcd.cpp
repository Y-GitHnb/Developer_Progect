#include "myTftLcd.h"
#include <pgmspace.h>

#include <SPI.h>
#include <Wire.h>
#include "room.h"
#include <TFT_eSPI.h>
#include "weatherData.h"
#include <utility>

#include "myRotary.h"
#include "myWs2812.h"
#include "myConfig.h"
#include "myWifi.h"

#include "font_size20.h"

#include "img.h"

#include "img_cartoon_spaceman.h"

#define TYPE_FONT ZdyLwFont_20 // YeZiFont_20

MyTftLcd myLcdClass = MyTftLcd(6, 0xFFFF);

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite clk = TFT_eSprite(&tft);
#include "deskConfig.h"
#include "inkAssets.h"
#include "sceneAssets.h"

namespace
{
	using namespace Desk;
	uint16_t paper, ink, seal;
	String place, sky, air, warning, details[13];
	uint32_t minuteStamp, bannerAt;
	int detailIndex;
	String remainder;
	bool warningTurn;
	uint16_t grays[16];

	void paint(int x, int y, int w, int h, const uint8_t *pixels)
	{
		uint16_t line[116];
		for (int j = 0; j < h; ++j)
		{
			for (int i = 0; i < w; i += 2)
			{
				uint8_t pair = pgm_read_byte(pixels++);
				line[i] = grays[pair >> 4];
				line[i + 1] = grays[pair & 15];
			}
			tft.pushImage(x, y + j, w, 1, line);
		}
	}

	// Each layout owns a separate clock, date, weather and illustration rectangle.
	enum Theme : uint8_t
	{
		Lotus = 1,
		Moon,
		Boat,
		Bamboo,
		Space
	};
	Theme active = Bamboo;
	struct Dial
	{
		const uint8_t *digits;
		int width, height, top, first, step, gap, radius;
	};
	const Dial dials[] = {
		{lotusDigits, 44, 64, 45, 15, 47, 22, 5},
		{moonDigits, 40, 58, 65, 21, 44, 22, 4},
		{boatDigits, 42, 60, 43, 19, 45, 22, 5},
		{ink_large, 44, 62, 46, 10, 45, 16, 4},
		{ink_large, 44, 62, 46, 10, 45, 16, 4}};
	void drawTime(int hourValue, int minuteValue)
	{
		const Dial &d = dials[active - 1];
		const int values[] = {hourValue / 10, hourValue % 10, minuteValue / 10, minuteValue % 10};
		for (int i = 0; i < 4; ++i)
		{
			int x = d.first + i * d.step + (i >= 2 ? d.gap : 0);
			paint(x, d.top, d.width, d.height, d.digits + values[i] * d.width * d.height / 2);
		}
		int cx = d.first + (3 * d.step + d.gap + d.width) / 2;
		tft.fillCircle(cx, d.top + d.height / 3, d.radius, ink);
		tft.fillCircle(cx, d.top + 3 * d.height / 4, d.radius, ink);
	}

	void landscape()
	{
		switch (active)
		{
		case Lotus:
			tft.pushImage(140, 112, 100, 95, lotusArt);
			tft.drawFastHLine(10, 37, 220, 0xb652);
			tft.drawFastHLine(10, 146, 122, 0xb652);
			tft.drawFastHLine(10, 208, 220, 0xb652);
			break;
		case Moon:
			tft.pushImage(0, 137, 240, 74, moonArt);
			break;
		case Boat:
			tft.pushImage(0, 132, 240, 77, boatArt);
			tft.drawFastHLine(8, 209, 224, 0xc5f4);
			break;
		case Bamboo:
			paint(124, 84, 116, 124, ink_bamboo);
			break;
		case Space:
			break;
		}
	}

	// 按完整 UTF-8 字符分页，剩余内容在下一轮显示。
	String takeLine(String &text, int width)
	{
		unsigned end = 0;
		while (end < text.length())
		{
			unsigned next = end + 1;
			while (next < text.length() && (text[next] & 0xc0) == 0x80)
				++next;
			if (tft.textWidth(text.substring(0, next)) > width)
				break;
			end = next;
		}
		String line = text.substring(0, end);
		text.remove(0, end);
		return line;
	}

	void beginText()
	{
		tft.loadFont(TYPE_FONT);
		tft.setTextDatum(ML_DATUM);
		tft.setTextColor(ink, paper);
	}

	void endText()
	{
		tft.unloadFont();
		tft.setTextDatum(TL_DATUM);
	}

	void banner()
	{
		static bool alert;
		if (!remainder.length())
		{
			alert = warning.length() && warningTurn;
			warningTurn = !alert;
			if (alert)
				remainder = warning;
			else
				for (int i = 0; i < 13; ++i)
				{
					remainder = details[detailIndex];
					detailIndex = (detailIndex + 1) % 13;
					remainder.trim();
					if (remainder.length() && remainder.indexOf("null") < 0)
						break;
					remainder = "";
				}
		}
		tft.fillRect(0, 211, 240, 29, paper);
		beginText();
		if (alert)
			tft.setTextColor(seal, paper);
		bool left = active == Bamboo || active == Space;
		tft.setTextDatum(left ? ML_DATUM : MC_DATUM);
		tft.drawString(takeLine(remainder, 216), left ? 13 : 120, 225);
		endText();
		bannerAt = millis();
	}

	void measure(String value, int y, bool humidity)
	{
		value.replace("%", "");
		if (!value.length() || value == "null")
			value = "--";
		int x = 14;
		for (unsigned i = 0; i < value.length() && x <= 84; ++i)
		{
			char ch = value[i];
			if (ch >= '0' && ch <= '9')
			{
				paint(x, y, 16, 23, ink_small + (ch - '0') * 16 * 23 / 2);
				x += 17;
			}
			else if (ch == '.')
			{
				tft.fillCircle(x + 2, y + 20, 2, ink);
				x += 6;
			}
			else if (ch == '-')
			{
				tft.fillRect(x, y + 12, 8, 2, ink);
				x += 10;
			}
		}
		tft.drawString(humidity ? "%" : "℃", x, y + 11);
	}

	void centered(String value, int x, int y, int maxWidth)
	{
		tft.setTextDatum(MC_DATUM);
		tft.drawString(takeLine(value, maxWidth), x, y);
		tft.setTextDatum(ML_DATUM);
	}

	void climateLabels()
	{
		const bool left = active == Bamboo || active == Space;
		const String temp = Room::temperatureText(), hum = Room::humidityText();
		beginText();
		if (left)
		{
			tft.fillRect(0, 147, 123, 61, paper);
			measure(temp, 151, false);
			measure(hum, 181, true);
		}
		else
		{
			String tv = temp, hv = hum;
			hv.replace("%", "");
			if (!tv.length() || tv == "null")
				tv = "--";
			if (!hv.length() || hv == "null")
				hv = "--";
			if (active == Lotus)
			{
				tft.fillRect(0, 149, 139, 35, paper);
				if (hv != "--" && tft.textWidth(hv + "%") > 60)
					hv = String(int(roundf(hv.toFloat())));
				if (tv != "--" && tft.textWidth(tv + "℃") > 72)
					tv = String(int(roundf(tv.toFloat())));
				centered(tv + "℃", 41, 166, 76);
				centered(hv + "%", 108, 166, 60);
			}
			else
			{
				int y = active == Moon ? 140 : 142;
				tft.fillRect(54, y - 12, 121, 25, paper);
				if (tft.textWidth(tv + "℃  " + hv + "%") > 118 && hv != "--")
					hv = String(int(roundf(hv.toFloat())));
				centered(tv + "℃  " + hv + "%", 114, y, 118);
			}
		}
		endText();
	}

	void weatherLabels()
	{
		const bool left = active == Bamboo || active == Space;
		tft.fillRect(0, 0, 240, 36, paper);
		beginText();
		String city = place.length() ? place : "天气";
		String status = sky.length() ? sky : "--";
		String grade = air;
		if (left)
			tft.fillCircle(17, 20, 4, seal);
		int limit = left ? 195 : 222;
		int gap = left ? 12 : 17;
		String a = takeLine(city, 80);
		String b = takeLine(status, limit - tft.textWidth(a) - tft.textWidth(grade) - 2 * gap);
		int total = tft.textWidth(a) + tft.textWidth(b) + tft.textWidth(grade) + 2 * gap;
		int x = left ? 31 : (240 - total) / 2;
		x += tft.drawString(a, x, 19) + gap;
		x += tft.drawString(b, x, 19) + gap;
		tft.drawString(grade, x, 19);
		endText();
		detailIndex = 0;
		warningTurn = true;
		remainder = "";
		banner();
	}
}

void MyTftLcd::drawWeatherFrame()
{
	active = static_cast<Theme>(g_gif_mode);
	const auto &theme = themes[active];
	paper = theme.paper;
	ink = theme.ink;
	seal = theme.seal;
	tft.resetViewport();
	tft.fillScreen(paper);
	Room::draw(tft, paper, ink, seal, true);
	for (int i = 0; i < 16; ++i)
		grays[i] = __builtin_bswap16(tft.alphaBlend(i * 17, paper, ink));
	grays[15] = __builtin_bswap16(paper);
	grays[0] = __builtin_bswap16(ink);
	landscape();
	minuteStamp = UINT32_MAX;
	weatherLabels();
	climateLabels();
	showClockData();
}

void MyTftLcd::showWeatherData(WeatherData &data)
{
	place = std::move(data.place);
	sky = std::move(data.sky);
	air = std::move(data.air);
	warning = std::move(data.warning);
	for (int i = 0; i < 13; ++i)
		details[i] = std::move(data.details[i]);
	weatherLabels();
}

void MyTftLcd::showClockData()
{
	if (Room::draw(tft, paper, ink, seal, false))
		climateLabels();
	time_t stamp = now();
	if (stamp < 1704067200)
	{
		if (minuteStamp == UINT32_MAX)
		{
			beginText();
			centered("正在校时", 120, 80, 210);
			endText();
			minuteStamp = 0;
		}
		if (millis() - bannerAt >= bannerMs)
			banner();
		return;
	}
	if (minuteStamp == 0)
		tft.fillRect(60, 65, 120, 30, paper);
	if (minuteStamp != stamp / 60)
	{
		minuteStamp = stamp / 60;
		drawTime(hour(stamp), minute(stamp));
		beginText();
		String date = myConfigClass.monthDay() + " " + myConfigClass.week();
		switch (active)
		{
		case Lotus:
			tft.fillRect(0, 113, 139, 29, paper);
			centered(date, 70, 127, 138);
			break;
		case Moon:
			tft.fillRect(0, 37, 240, 26, paper);
			centered(date, 120, 50, 222);
			break;
		case Boat:
			tft.fillRect(0, 105, 240, 25, paper);
			centered(date, 120, 117, 222);
			break;
		default:
			tft.fillRect(0, 112, 158, 34, paper);
			tft.drawString(date, 13, 129);
		}
		endText();
	}
	if (millis() - bannerAt >= bannerMs)
		banner();
}

MyTftLcd::MyTftLcd(byte load_num, uint16_t background_color)
{
	this->g_load_num = load_num;
	this->g_background_color = background_color;

	this->g_gif_mode = 4;
}

/**
 * @brief 初始化TFT LCD显示屏
 *
 * 该函数用于初始化TFT LCD显示屏，设置显示旋转角度并清屏
 */
void MyTftLcd::init(void)
{
	TJpgDec.setJpgScale(1);
	TJpgDec.setSwapBytes(true);
	TJpgDec.setCallback(MyTftLcd::outPut);

	// 初始化TFT LCD硬件
	tft.init();

	// 设置屏幕显示的旋转角度，参数为：0, 1, 2, 3
	// 分别代表 0°、90°、180°、270°
	tft.setRotation(lcdRotation);
	Room::begin();

	// 清屏，填充黑色背景
	tft.fillScreen(TFT_BLACK);
	tft.setViewport(40, 0, 240, 240);
}

void MyTftLcd::screenBackLight()
{
	Room::update();
	int duty = manualBrightness;
	if (g_auto_bright)
		duty = Room::brightness();
	if (ledcRead(0) != duty)
		ledcWrite(0, duty);
}

bool MyTftLcd::outPut(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap)
{
	// 边界检测
	if (x >= tft.width() || y >= tft.height())
		return false;

	tft.pushImage(x, y, w, h, bitmap); // 图片
	return true;
}

/**
 * @brief 显示连接加载动画
 * @param time 延时时间（毫秒）
 * @param num 加载进度增量
 */
void MyTftLcd::loading(byte time, byte num)
{
	clk.setColorDepth(8);	   // 颜色深度
	clk.createSprite(200, 50); // TFT_eSprite 范围大小
	clk.fillSprite(0x0000);	   // 填充背景色
	clk.loadFont(TYPE_FONT);   // 字体

	clk.drawRoundRect(0, 0, 200, 16, 8, 0xFFFF);			  // 边框
	clk.fillRoundRect(3, 3, this->g_load_num, 10, 5, 0xFFFF); // 进度

	clk.setTextDatum(CC_DATUM);			 // 文本居中
	clk.setTextColor(TFT_WHITE, 0x0000); // 文本颜色
	clk.drawString("正在连接 " + wifiConfig.ssid + " ...", 100, 40, 2);
	clk.pushSprite(20, 110); // 显示
	clk.deleteSprite();		 // 释放

	// 更新加载进度
	this->g_load_num += num;
	if (this->g_load_num >= 194)
	{
		this->g_load_num = 194;
	}
	delay(time);

	clk.unloadFont(); // 释放字体
}

/**
 * @brief 显示WiFi连接失败的图片提示
 */
void MyTftLcd::displayConnectWifiFalse(void)
{
	// 配置JPEG解码参数

	// 屏幕绘制 WiFi 失败提示图片
	TJpgDec.drawJpg(0, 0, wifiFalseImg, sizeof(wifiFalseImg));

	delay(5000);
}

/**
 * @brief 显示WiFi连接的图片提示
 */
void MyTftLcd::connectWifi(void)
{

	TJpgDec.drawJpg(0, 0, setWifiImg, sizeof(setWifiImg));
}

// 先选桌面，再联网。转动后停止倒计时，等待确认。
void MyTftLcd::setupWifiShow(void)
{
	constexpr int slot = 3;
	uint8_t saved = EEPROM.read(slot);
	if (saved == 6)
		saved = Bamboo;
	if (saved < 1 || saved > Space)
		saved = EEPROM.read(2) == 3 ? 5 : 4;
	g_gif_mode = saved;
	const uint32_t origin = myRotaryClass.position();
	bool selecting = false;
	int last = -1, lastSeconds = -1;
	tft.fillScreen(TFT_BLACK);
	tft.loadFont(TYPE_FONT);
	tft.setTextDatum(MC_DATUM);
	tft.setTextColor(TFT_WHITE, TFT_BLACK);
	const uint32_t start = millis();
	while (true)
	{
		int delta = rotaryDelta(myRotaryClass.position(), origin);
		if (delta != 0)
			selecting = true;
		int item = rotaryIndex(saved, delta, modeCount);
		uint32_t elapsed = millis() - start;
		int seconds = selecting ? 0 : 6 - int(elapsed / 1000);
		if (item != last || seconds != lastSeconds)
		{
			last = item;
			lastSeconds = seconds;
			tft.fillRect(0, 56, 240, 122, TFT_BLACK);
			if (!selecting)
				tft.drawString(String(seconds) + "秒", 120, 72);
			tft.drawString(String("Mode ") + item + "  " + modeNames[item], 120, 110);
			tft.drawString("旋转选择  按下确认", 120, 148);
		}
		if (myRotaryClass.isPressed())
		{
			delay(25);
			if (!myRotaryClass.isPressed())
				continue;
			while (myRotaryClass.isPressed())
				delay(10);
			delay(30);
			if (item == 0)
			{
				tft.unloadFont();
				tft.setTextDatum(TL_DATUM);
				myWifiClass.config();
				ESP.restart();
				return;
			}
			g_gif_mode = item;
			EEPROM.write(slot, item);
			EEPROM.commit();
			break;
		}
		if (!selecting && elapsed >= 6000)
			break;
		delay(10);
	}
	tft.unloadFont();
	tft.setTextDatum(TL_DATUM);

	// 若广告标志位为真，则播放广告画面并进行倒计时
	if (g_ad_flag == true)
	{
		TJpgDec.drawJpg(0, 0, guanggao, sizeof(guanggao)); // 显示图片

		// 创建倒计时显示区域
		clk.loadFont(TYPE_FONT);
		clk.createSprite(40, 30);

		// 循环显示倒计时数字
		for (int i = bootImageSeconds; i > 0; i--)
		{
			clk.fillSprite(g_background_color); // 清除旧内容
			clk.setTextDatum(CC_DATUM);			// 居中文本
			clk.setTextColor(TFT_BLACK, g_background_color);
			clk.drawString(String(i) + "秒", 20, 15);
			clk.pushSprite(200, 210); // 推送至屏幕右下角
#if WS2812_ON
			myWs2812Class.pollColor();
#endif
			delay(1000); // 等待一秒
		}

		clk.deleteSprite();
		clk.unloadFont();
	}

	tft.fillScreen(TFT_BLACK); // 清空整个屏幕
	delay(100);
	tft.setTextColor(TFT_BLACK, g_background_color);

	myWifiClass.init();
	// 执行WiFi连接流程
	myWifiClass.connectWifi();

	drawWeatherFrame();
}

void MyTftLcd::showGif()
{
	if (active != Space)
		return;
	static uint32_t previous;
	static int frame;
	if (millis() - previous < 100)
		return;
	previous = millis();
	struct Frame
	{
		const uint8_t *data;
		size_t bytes;
	};
	static const Frame frames[] = {
		{img_spaceman_00, sizeof(img_spaceman_00)},
		{img_spaceman_01, sizeof(img_spaceman_01)},
		{img_spaceman_02, sizeof(img_spaceman_02)},
		{img_spaceman_03, sizeof(img_spaceman_03)},
		{img_spaceman_04, sizeof(img_spaceman_04)},
		{img_spaceman_05, sizeof(img_spaceman_05)},
		{img_spaceman_06, sizeof(img_spaceman_06)},
		{img_spaceman_07, sizeof(img_spaceman_07)},
		{img_spaceman_08, sizeof(img_spaceman_08)},
		{img_spaceman_09, sizeof(img_spaceman_09)},
	};
	const Frame &pic = frames[frame];
	frame = (frame + 1) % 10;
	TJpgDec.drawJpg(148, 133, pic.data, pic.bytes);
}

void MyTftLcd::restoreWeather()
{
	drawWeatherFrame();
}

const uint8_t *MyTftLcd::chineseFont() const
{
	return TYPE_FONT;
}
