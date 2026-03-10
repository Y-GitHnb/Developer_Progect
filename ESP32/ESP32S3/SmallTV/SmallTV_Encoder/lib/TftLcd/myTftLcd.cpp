#include "myTftLcd.h"

#include "font_size20.h"
#include "font_size32.h"

#include "img.h"

#include "img_cartoon_circle.h"
#include "img_cartoon_play.h"
#include "img_cartoon_sleep.h"
#include "img_cartoon_spaceman.h"

#include "img_humiture.h"
#include "img_weather.h"

#define TYPE_FONT ZdyLwFont_20 // YeZiFont_20

MyTftLcd myLcdClass = MyTftLcd(6, 0xFFFF);

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite clk = TFT_eSprite(&tft);
TFT_eSprite clkBanner = TFT_eSprite(&tft);
TFT_eSprite clkButtonBanner = TFT_eSprite(&tft);

MyTftLcd::MyTftLcd(byte load_num, uint16_t background_color)
{
	this->g_load_num = load_num;
	this->g_background_color = background_color;

	this->g_gif_mode = 1;

	this->g_temp = "";
	this->g_hum = "";

	memset(g_scroll_text, 0, sizeof(g_scroll_text));
	this->g_scroll_text_index = 0;

	memset(g_button_scroll_text, 0, sizeof(g_button_scroll_text));
	this->g_button_scroll_text_index = 0;
}

/**
 * @brief 初始化TFT LCD显示屏
 *
 * 该函数用于初始化TFT LCD显示屏，设置显示旋转角度并清屏
 */
void MyTftLcd::init(void)
{
	// 初始化TFT LCD硬件
	tft.init();

	// 设置屏幕显示的旋转角度，参数为：0, 1, 2, 3
	// 分别代表 0°、90°、180°、270°
	tft.setRotation(0);

	// 清屏，填充黑色背景
	tft.fillScreen(TFT_BLACK);
}

/**
 * @brief 对LCD背光传感器数据进行滤波处理
 *
 * 该函数通过读取光照传感器(LDR)的模拟值，使用中位值平均滤波算法
 * 来获得更稳定的背光控制信号。首先采集10个样本数据，然后去除
 * 最大值和最小值，对剩余数据求平均值
 *
 * @return int 返回经过滤波处理后的传感器数值
 */
int MyTftLcd::backLightFilter(void)
{
	const static uint8_t m_filter_len = 20; // 滤波器长度
	int m_filter_count = 0;					// 滤波次数
	int m_filter_buf[m_filter_len] = {0};	// 滤波缓冲区

	// 采集10个传感器原始数据样本
	for (uint8_t i = 0; i < m_filter_len; i++)
	{
		m_filter_buf[i] = analogRead(SUN_PIN);
		delay(1);
	}

	// 初始化最大值、最小值和总和
	int m_filter_max = m_filter_buf[0]; // 滤波最大值
	int m_filter_min = m_filter_buf[0]; // 滤波最小值
	int m_filter_sum = m_filter_buf[0]; // 滤波和计算

	// 遍历缓冲区，找出最大值和最小值，同时计算总和并移动数据
	for (uint8_t i = m_filter_len - 1; i > 0; i--)
	{
		if (m_filter_buf[i] > m_filter_max)
			m_filter_max = m_filter_buf[i];

		else if (m_filter_buf[i] < m_filter_min)
			m_filter_min = m_filter_buf[i];

		m_filter_sum += m_filter_buf[i];

		m_filter_buf[i] = m_filter_buf[i - 1];
	}

	// 中位值平均滤波：去除最大值和最小值后求平均，+m_filter_count/2用于四舍五入
	m_filter_count = m_filter_len - 2;
	m_filter_sum = m_filter_sum - m_filter_max - m_filter_min + m_filter_count / 2;
	m_filter_sum = m_filter_sum / m_filter_count;

	return m_filter_sum;
}

/**
 * @brief 控制屏幕背光亮度
 *
 * 根据自动亮度控制开关的状态，设置LCD屏幕的背光亮度
 * 当自动亮度开启时，通过滤波算法计算出合适的亮度值
 * 当自动亮度关闭时，使用固定的亮度值
 */
void MyTftLcd::screenBackLight(void)
{
	static int m_time = 0;

	if (millis() - m_time > 1000)
	{
		m_time = millis();

		switch (g_auto_bright)
		{
		case true:
		{
			// 获取经过滤波处理的背光亮度值，并映射到PWM输出范围
			int m_filter_value = this->backLightFilter();
			ledcWrite(0, map(m_filter_value, 0, 4095, 0, 255));
			break;
		}

		case false:
		{
			// 设置固定亮度值
			ledcWrite(0, 150);
			break;
		}
		}
	}
}

/**
 * @brief 在TFT LCD屏幕上输出图像
 * @param x 图像显示的起始X坐标
 * @param y 图像显示的起始Y坐标
 * @param w 图像的宽度
 * @param h 图像的高度
 * @param bitmap 指向图像数据的指针
 * @return bool 返回true表示成功输出图像，返回false表示图像超出屏幕边界
 */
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
	TJpgDec.setJpgScale(1);				   // 设置JPEG缩放比例为1(原始大小)
	TJpgDec.setSwapBytes(true);			   // 设置字节交换模式
	TJpgDec.setCallback(MyTftLcd::outPut); // 设置解码后的输出回调函数

	// 屏幕绘制 WiFi 失败提示图片
	TJpgDec.drawJpg(0, 0, wifiFalseImg, sizeof(wifiFalseImg));

	delay(5000);
}

/**
 * @brief 显示WiFi连接的图片提示
 */
void MyTftLcd::connectWifi(void)
{
	TJpgDec.setJpgScale(1);				   // 设置JPEG缩放比例为1(原始大小)
	TJpgDec.setSwapBytes(true);			   // 设置字节交换模式
	TJpgDec.setCallback(MyTftLcd::outPut); // 设置解码后的输出回调函数

	TJpgDec.drawJpg(0, 0, setWifiImg, sizeof(setWifiImg));
}

/**
 * @brief 设置WiFi显示界面，并根据按键长按时长执行不同功能。
 *
 * 此函数通过检测BUTTON_PIN引脚状态判断是否处于按键按下状态，
 * 并依据按键持续时间决定进入配网模式、切换动画或控制广告开关等功能。
 * 同时会在屏幕上实时显示倒计时提示信息。
 *
 * 1-转圈
 * 2-耍杂技
 * 3-太空人
 * 4-睡觉
 * 5-WIFI配置
 * 6-广告开启/关闭
 */
void MyTftLcd::setupWifiShow(void)
{
	bool m_tool_flag = false;
	int m_button_flag = 0;
	uint8_t m_mode_flag = 0;

	while (1)
	{
		// 加载字体并创建精灵用于屏幕绘制
		clk.loadFont(TYPE_FONT);
		clk.createSprite(240, 80);						 // 创建一个宽240高80的绘图区域
		clk.setTextDatum(CC_DATUM);						 // 设置文本对齐方式为中心对齐
		clk.setTextColor(TFT_WHITE, g_background_color); // 设置文字颜色与背景色

		clk.drawString("" + String(5 - millis() / 1000) + "秒" + " 按侧边键进入配置", 120, 40);

		// 将精灵内容推送到屏幕指定位置并清理资源
		clk.pushSprite(0, 80);
		clk.deleteSprite();
		clk.unloadFont(); // 释放已加载字体

		if (myRotaryClass.button() == KEY_ON)
		{
			m_tool_flag = true;
#if WS2812_ON
			myWs2812Class.showColor(WS2812_COLOR_YELLOW);
#endif
			delay(1000);
			break;
		}

		if ((millis() / 1000) > 5)
		{
#if WS2812_ON
			myWs2812Class.showColor(WS2812_COLOR_GREEN);
#endif
			break;
		}
	}

	// 检测按键是否仍处于按下状态
	while (m_tool_flag)
	{
		m_button_flag = abs(myRotaryClass.g_now_pos) % 7;

		// 加载字体并创建精灵用于屏幕绘制
		clk.loadFont(TYPE_FONT);
		clk.createSprite(240, 80);						 // 创建一个宽240高80的绘图区域
		clk.setTextDatum(CC_DATUM);						 // 设置文本对齐方式为中心对齐
		clk.setTextColor(TFT_WHITE, g_background_color); // 设置文字颜色与背景色

		switch (m_button_flag)
		{
		case 0:
			m_mode_flag = 0;
			clk.drawString("Mode" + String(m_button_flag) + " 侧边键进入系统", 120, 40);
			break;
		case 1:
			m_mode_flag = 1;
			clk.drawString("Mode" + String(m_button_flag) + " 动画:转圈", 120, 40);
			break;
		case 2:
			m_mode_flag = 2;
			clk.drawString("Mode" + String(m_button_flag) + " 动画:耍杂技", 120, 40);
			break;
		case 3:
			m_mode_flag = 3;
			clk.drawString("Mode" + String(m_button_flag) + " 动画:太空人", 120, 40);
			break;
		case 4:
			m_mode_flag = 4;
			clk.drawString("Mode" + String(m_button_flag) + " 动画:睡觉", 120, 40);
			break;
		case 5:
			m_mode_flag = 5;
			clk.drawString("Mode" + String(m_button_flag) + " 配网模式", 120, 40);
			break;
		case 6:
			m_mode_flag = 6;
			if (g_ad_flag == 0)
				clk.drawString("Mode" + String(m_button_flag) + " 广告:OFF——ON", 120, 40);
			else
				clk.drawString("Mode" + String(m_button_flag) + " 广告:ON——OFF", 120, 40);
			break;
		}

		// 将精灵内容推送到屏幕指定位置并清理资源
		clk.pushSprite(0, 80);
		clk.deleteSprite();
		clk.unloadFont(); // 释放已加载字体

		if (myRotaryClass.button() == KEY_ON)
		{
#if WS2812_ON
			myWs2812Class.showColor(WS2812_COLOR_GREEN);
#endif
			delay(500);
			break;
		}
	}

	switch (m_mode_flag)
	{
	case 1:
	{
		EEPROM.write(1, 1);
		EEPROM.commit();
		break;
	}
	case 2:
	{
		EEPROM.write(1, 2);
		EEPROM.commit();
		break;
	}
	case 3:
	{
		EEPROM.write(1, 3);
		EEPROM.commit();
		break;
	}
	case 4:
	{
		EEPROM.write(1, 4);
		EEPROM.commit();
		break;
	}
	case 5:
	{
		this->connectWifi();
		break;
	}
	case 6:
	{
		g_ad_flag = !g_ad_flag;
		EEPROM.write(0, g_ad_flag);
		EEPROM.commit(); // 保存设置 EEPROM

		// 显示当前广告开关状态
		clk.loadFont(TYPE_FONT);
		clk.createSprite(240, 80);
		clk.setTextDatum(CC_DATUM);
		clk.setTextColor(TFT_WHITE, g_background_color);

		if (g_ad_flag)
			clk.drawString("启动广告打开", 120, 40);
		else
			clk.drawString("启动广告关闭", 120, 40);

		clk.pushSprite(0, 80);
		clk.deleteSprite();
		clk.unloadFont();

		delay(3000); // 延迟等待用户查看结果
		break;
	}

	default:
		break;
	}

	// 更新全局变量g_gif_mode以反映最新选择的动画类型
	g_gif_mode = EEPROM.read(1);

	// 若广告标志位为真，则播放广告画面并进行倒计时
	if (g_ad_flag == true)
	{
		TJpgDec.setJpgScale(1);							   // 不缩放图像
		TJpgDec.setSwapBytes(true);						   // 开启字节交换
		TJpgDec.setCallback(MyTftLcd::outPut);			   // 设置解码后输出回调函数
		TJpgDec.drawJpg(0, 0, guanggao, sizeof(guanggao)); // 显示图片

		// 创建倒计时显示区域
		clk.loadFont(TYPE_FONT);
		clk.createSprite(40, 30);

		// 循环显示倒计时数字
		for (int i = 7; i > 0; i--)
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

	// 执行WiFi连接流程
	myWifiClass.connectWifi();

	// 初始化JPEG解码器相关参数
	TJpgDec.setJpgScale(1);
	TJpgDec.setSwapBytes(true);
	TJpgDec.setCallback(MyTftLcd::outPut);
	// 显示结束页（如二维码）
	TJpgDec.drawJpg(0, 0, start_end, sizeof(start_end));
#if WS2812_ON
	myWs2812Class.showColor(WS2812_COLOR_AQUA);
#endif
	delay(4000);

	// 绘制主界面视口结构
	tft.fillScreen(0x0000);
	tft.fillRoundRect(0, 0, 240, 240, 0, g_background_color); // 主体填充背景

	// 绘制分割线条
	tft.drawFastHLine(0, 0, 240, TFT_BLACK);
	tft.drawFastHLine(0, 34, 240, TFT_BLACK);
	tft.drawFastHLine(0, 200, 240, TFT_BLACK);

	tft.drawFastVLine(150, 0, 34, TFT_BLACK);

	tft.drawFastHLine(0, 166, 240, TFT_BLACK);

	tft.drawFastVLine(60, 166, 34, TFT_BLACK);
	tft.drawFastVLine(160, 166, 34, TFT_BLACK);

	// 根据城市编码长度决定获取天气还是重新获取城市编码
	if (g_city_code.length() >= 8)
	{
#if WS2812_ON
		myWs2812Class.showColor(WS2812_COLOR_CYAN);
#endif
		myWebClass.getCityWeater(); // 获取天气数据
	}
	else
	{
#if WS2812_ON
		myWs2812Class.showColor(WS2812_COLOR_CYAN);
#endif
		myWebClass.getCityCode(); // 获取城市编码
	}
}

/**
 * @brief 显示天气数据到 LCD 屏幕上
 *
 * 此函数用于解析并显示来自不同数据源的天气信息，包括城市名称、当前温度、湿度、空气质量指数（AQI）、
 * 天气状况图标、风向风速等，并根据空气质量等级和气象预警等级设置相应的颜色提示。
 * 同时还支持滚动字幕形式展示部分天气建议与警告信息。
 *
 * @param cityDZ     指向包含地区天气详情的JSON字符串指针（如天气现象）
 * @param dataSK     指向包含实况天气数据的JSON字符串指针（如温度、湿度、AQI等）
 * @param dataFC     指向包含未来预报数据的JSON字符串指针（如最高/最低温）
 * @param dataSuggest 指向包含生活指数建议的JSON字符串指针（如紫外线、穿衣建议等）
 * @param dataWarn   指向包含气象预警信息的JSON字符串指针（如蓝色、黄色预警等）
 */
void MyTftLcd::showWeaterData(String *cityDZ, String *dataSK, String *dataFC, String *dataSuggest, String *dataWarn)
{
	DynamicJsonDocument doc(8192);
	deserializeJson(doc, *dataSK);
	JsonObject sk = doc.as<JsonObject>();

	/***绘制相关文字***/
	clk.setColorDepth(8);
	clk.loadFont(TYPE_FONT);

	this->g_temp = sk["temp"].as<String>();
	this->g_hum = sk["SD"].as<String>();

	// 绘制城市名称
	clk.createSprite(88, 32);
	clk.fillSprite(g_background_color);
	clk.setTextDatum(CC_DATUM);
	clk.setTextColor(TFT_BLACK, g_background_color);
	clk.drawString(sk["cityname"].as<String>(), 44, 18);
	clk.pushSprite(151, 1);
	clk.deleteSprite();

	// 根据AQI值判断空气质量等级及对应颜色
	uint16_t m_pm25_color;
	String m_pm25_txt;
	int m_pm25_concen = sk["aqi"];

	if (m_pm25_concen >= 301)
	{
		m_pm25_color = tft.color565(255, 36, 0); // 严重污染
		m_pm25_txt = "严重";
	}
	else if (m_pm25_concen >= 201 && m_pm25_concen <= 300)
	{
		m_pm25_color = tft.color565(136, 11, 32); // 重度污染
		m_pm25_txt = "重度";
	}
	else if (m_pm25_concen >= 151 && m_pm25_concen <= 200)
	{
		m_pm25_color = tft.color565(186, 55, 121); // 中度污染
		m_pm25_txt = "中度";
	}
	else if (m_pm25_concen >= 101 && m_pm25_concen <= 160)
	{
		m_pm25_color = tft.color565(242, 159, 57); // 轻度污染
		m_pm25_txt = "轻度";
	}
	else if (m_pm25_concen >= 51 && m_pm25_concen <= 100)
	{
		m_pm25_color = tft.color565(247, 219, 100); // 良好
		m_pm25_txt = "良";
	}
	else if (m_pm25_concen >= 0 && m_pm25_concen <= 50)
	{
		m_pm25_color = tft.color565(156, 202, 127); // 优秀
		m_pm25_txt = "优";
	}

	// 绘制空气质量标签
	clk.createSprite(50, 24);
	clk.fillSprite(g_background_color);
	clk.fillRoundRect(0, 0, 50, 24, 4, m_pm25_color);
	clk.setTextDatum(CC_DATUM);
	clk.setTextColor(0xFFFF);
	clk.drawString(m_pm25_txt, 25, 14);
	clk.pushSprite(5, 140);
	clk.deleteSprite();

	// 构造左上角滚动文本内容
	g_scroll_text[0] = "实时天气 " + sk["weather"].as<String>();
	g_scroll_text[1] = "空气质量 " + m_pm25_txt;
	g_scroll_text[2] = "风向 " + sk["WD"].as<String>() + sk["WS"].as<String>();

	// 解析地区天气代码以确定天气图标
	deserializeJson(doc, *cityDZ);
	JsonObject dz = doc.as<JsonObject>();
	g_scroll_text[3] = "今日 " + dz["weather"].as<String>();

	String m_weather_text = dz["weathercode"].as<String>();
	myWebClass.g_weather_code = m_weather_text.substring(1, m_weather_text.length() + 1).toInt();

	// 根据天气代码选择并绘制对应的天气图标
	switch (myWebClass.g_weather_code)
	{
	case 0:
		TJpgDec.drawJpg(10, 105, d00_40X30, sizeof(d00_40X30));
		break;
	case 1:
		TJpgDec.drawJpg(10, 105, d01_40X30, sizeof(d01_40X30));
		break;
	case 2:
		TJpgDec.drawJpg(10, 105, d02_40X30, sizeof(d02_40X30));
		break;
	case 3:
		TJpgDec.drawJpg(10, 105, d03_40X30, sizeof(d03_40X30));
		break;
	case 4:
		TJpgDec.drawJpg(10, 105, d04_40X30, sizeof(d04_40X30));
		break;
	case 5:
		TJpgDec.drawJpg(10, 105, d05_40X30, sizeof(d05_40X30));
		break;
	case 6:
		TJpgDec.drawJpg(10, 105, d06_40X30, sizeof(d06_40X30));
		break;
	case 7:
		TJpgDec.drawJpg(10, 105, d07_40X30, sizeof(d07_40X30));
		break;
	case 8:
		TJpgDec.drawJpg(10, 105, d08_40X30, sizeof(d08_40X30));
		break;
	case 9:
		TJpgDec.drawJpg(10, 105, d09_40X30, sizeof(d09_40X30));
		break;
	case 10:
		TJpgDec.drawJpg(10, 105, d10_40X30, sizeof(d10_40X30));
		break;
	case 11:
		TJpgDec.drawJpg(10, 105, d11_40X30, sizeof(d11_40X30));
		break;
	case 12:
		TJpgDec.drawJpg(10, 105, d12_40X30, sizeof(d12_40X30));
		break;
	case 13:
		TJpgDec.drawJpg(10, 105, d13_40X30, sizeof(d13_40X30));
		break;
	case 14:
		TJpgDec.drawJpg(10, 105, d14_40X30, sizeof(d14_40X30));
		break;
	case 15:
		TJpgDec.drawJpg(10, 105, d15_40X30, sizeof(d15_40X30));
		break;
	case 16:
		TJpgDec.drawJpg(10, 105, d16_40X30, sizeof(d16_40X30));
		break;
	case 17:
		TJpgDec.drawJpg(10, 105, d17_40X30, sizeof(d17_40X30));
		break;
	case 18:
		TJpgDec.drawJpg(10, 105, d18_40X30, sizeof(d18_40X30));
		break;
	case 19:
		TJpgDec.drawJpg(10, 105, d19_40X30, sizeof(d19_40X30));
		break;
	case 20:
		TJpgDec.drawJpg(10, 105, d20_40X30, sizeof(d20_40X30));
		break;
	case 21:
		TJpgDec.drawJpg(10, 105, d21_40X30, sizeof(d21_40X30));
		break;
	case 22:
		TJpgDec.drawJpg(10, 105, d22_40X30, sizeof(d22_40X30));
		break;
	case 23:
		TJpgDec.drawJpg(10, 105, d23_40X30, sizeof(d23_40X30));
		break;
	case 24:
		TJpgDec.drawJpg(10, 105, d24_40X30, sizeof(d24_40X30));
		break;
	case 25:
		TJpgDec.drawJpg(10, 105, d25_40X30, sizeof(d25_40X30));
		break;
	case 26:
		TJpgDec.drawJpg(10, 105, d26_40X30, sizeof(d26_40X30));
		break;
	case 27:
		TJpgDec.drawJpg(10, 105, d27_40X30, sizeof(d27_40X30));
		break;
	case 28:
		TJpgDec.drawJpg(10, 105, d28_40X30, sizeof(d28_40X30));
		break;
	case 29:
		TJpgDec.drawJpg(10, 105, d29_40X30, sizeof(d29_40X30));
		break;
	case 30:
		TJpgDec.drawJpg(10, 105, d30_40X30, sizeof(d30_40X30));
		break;
	case 31:
		TJpgDec.drawJpg(10, 105, d31_40X30, sizeof(d31_40X30));
		break;
	case 32:
		TJpgDec.drawJpg(10, 105, d32_40X30, sizeof(d32_40X30));
		break;
	case 33:
		TJpgDec.drawJpg(10, 105, d33_40X30, sizeof(d33_40X30));
		break;
	case 49:
		TJpgDec.drawJpg(10, 105, d49_40X30, sizeof(d49_40X30));
		break;
	case 53:
		TJpgDec.drawJpg(10, 105, d53_40X30, sizeof(d53_40X30));
		break;
	case 54:
		TJpgDec.drawJpg(10, 105, d54_40X30, sizeof(d54_40X30));
		break;
	case 55:
		TJpgDec.drawJpg(10, 105, d55_40X30, sizeof(d55_40X30));
		break;
	case 56:
		TJpgDec.drawJpg(10, 105, d56_40X30, sizeof(d56_40X30));
		break;
	case 57:
		TJpgDec.drawJpg(10, 105, d57_40X30, sizeof(d57_40X30));
		break;
	case 58:
		TJpgDec.drawJpg(10, 105, d58_40X30, sizeof(d58_40X30));
		break;
	case 301:
		TJpgDec.drawJpg(10, 105, d301_40X30, sizeof(d301_40X30));
		break;
	case 302:
		TJpgDec.drawJpg(10, 105, d302_40X30, sizeof(d302_40X30));
		break;
	default:
		break;
	}

	// 解析未来天气预报数据并更新滚动文本
	deserializeJson(doc, *dataFC);
	JsonObject fc = doc.as<JsonObject>();

	g_scroll_text[4] = "最低温度 " + fc["fd"].as<String>() + "℃";
	g_scroll_text[5] = "最高温度 " + fc["fc"].as<String>() + "℃";

	clk.unloadFont(); // 卸载已加载字体

	// 解析生活建议数据并填充按钮区域滚动文本数组
	deserializeJson(doc, *dataSuggest);
	JsonObject dataSuggestJson = doc.as<JsonObject>();
	g_button_scroll_text[0] = dataSuggestJson["lk_name"].as<String>() + " " + dataSuggestJson["lk_hint"].as<String>();
	g_button_scroll_text[1] = dataSuggestJson["cl_name"].as<String>() + " " + dataSuggestJson["cl_hint"].as<String>();
	g_button_scroll_text[2] = dataSuggestJson["uv_name"].as<String>() + " " + dataSuggestJson["uv_hint"].as<String>();
	g_button_scroll_text[3] = dataSuggestJson["ct_name"].as<String>() + " " + dataSuggestJson["ct_hint"].as<String>();
	g_button_scroll_text[4] = dataSuggestJson["gm_name"].as<String>() + " " + dataSuggestJson["gm_hint"].as<String>();
	g_button_scroll_text[5] = dataSuggestJson["ys_name"].as<String>() + " " + dataSuggestJson["ys_hint"].as<String>();
	g_button_scroll_text[6] = dataSuggestJson["pl_name"].as<String>() + " " + dataSuggestJson["pl_hint"].as<String>();
	g_button_scroll_text[7] = dataSuggestJson["co_name"].as<String>() + " " + dataSuggestJson["co_hint"].as<String>();

	// 解析气象预警数据并处理预警级别颜色
	deserializeJson(doc, *dataWarn);
	JsonObject m_data_warnjson = doc.as<JsonObject>();

	uint16_t m_weather_warn_Bg_color;
	int m_warn_number = m_data_warnjson["w4"].as<int>();
	int m_warn_value = m_data_warnjson["w6"].as<int>();
	Serial.println("Meteorological Warning Number: " + String(m_warn_number) + " Class: " + String(m_warn_value));

	// 设置预警背景颜色
	switch (m_warn_value)
	{
	case 1:
		m_weather_warn_Bg_color = tft.color565(0, 128, 255);
		break; // 蓝色预警
	case 2:
		m_weather_warn_Bg_color = tft.color565(255, 204, 51);
		break; // 黄色预警
	case 3:
		m_weather_warn_Bg_color = tft.color565(255, 153, 0);
		break; // 橙色预警
	case 4:
		m_weather_warn_Bg_color = tft.color565(255, 0, 0);
		break; // 红色预警
	default:
		Serial.println("NULL");
		break;
	}

	// 若存在有效预警信息则绘制预警标签
	if (m_data_warnjson["w5"].as<String>() != "null")
	{
		clk.loadFont(TYPE_FONT);
		clk.createSprite(90, 24);
		clk.fillSprite(g_background_color);
		clk.fillRoundRect(0, 0, 90, 24, 5, m_weather_warn_Bg_color);
		clk.setTextDatum(CC_DATUM);
		clk.setTextColor(TFT_WHITE);
		clk.drawString(m_data_warnjson["w5"].as<String>(), 45, 14);
		clk.pushSprite(145, 140);
		clk.deleteSprite();
		clk.unloadFont();
		clk.unloadFont();
	}
}

/**
 * @brief 显示时钟数据到TFT LCD屏幕上
 *
 * 该函数用于在TFT LCD上显示当前的时间信息，包括小时、分钟、秒、星期和月日
 * 使用了精灵（sprite）机制来分别绘制各个时间部分，并通过字体加载实现不同样式的文本显示
 * 函数内部使用静态变量记录上次更新时间，确保每秒只刷新一次屏幕
 */
void MyTftLcd::showClockData(void)
{
	static time_t m_show_prev_time = 0;

	// 检查是否需要更新时间显示（每秒更新一次）
	if (now() != m_show_prev_time)
	{
		m_show_prev_time = now();

		clk.setColorDepth(8); // 设置颜色深度为8位

		/*** 中间时间区 ***/
		// 绘制时分信息：创建一个140x48大小的精灵，设置文本样式并绘制“时:分”
		clk.createSprite(140, 48);
		clk.fillSprite(g_background_color);
		clk.setTextDatum(CC_DATUM);
		clk.setTextColor(TFT_BLACK, g_background_color);
		clk.drawString(myConfigClass.hourMinute(), 70, 24, 7);
		clk.pushSprite(28, 40);
		clk.deleteSprite();

		// 绘制秒钟信息：加载SEC_FONT_32字体，创建40x28大小的精灵并绘制秒数
		clk.loadFont(SEC_FONT_32);
		clk.createSprite(40, 28);
		clk.fillSprite(g_background_color);
		clk.setTextDatum(CC_DATUM);
		clk.setTextColor(TFT_BLACK, g_background_color);
		clk.drawString(myConfigClass.disposeHourData(second()), 20, 12);
		clk.pushSprite(170, 55);
		clk.deleteSprite();

		clk.unloadFont();
		/*** 中间时间区 ***/

		/*** 底部 ***/
		clk.loadFont(TYPE_FONT);
		// 绘制星期信息：创建58x32大小的精灵并绘制星期字符串
		clk.createSprite(58, 32);
		clk.fillSprite(g_background_color);
		clk.setTextDatum(CC_DATUM);
		clk.setTextColor(TFT_BLACK, g_background_color);
		clk.drawString(myConfigClass.week(), 29, 16);
		clk.pushSprite(1, 168);
		clk.deleteSprite();

		// 绘制月日信息：创建98x32大小的精灵并绘制月日字符串
		clk.createSprite(98, 32);
		clk.fillSprite(g_background_color);
		clk.setTextDatum(CC_DATUM);
		clk.setTextColor(TFT_BLACK, g_background_color);
		clk.drawString(myConfigClass.monthDay(), 49, 16);
		clk.pushSprite(61, 168);
		clk.deleteSprite();

		clk.unloadFont();
		/*** 底部 ***/
	}
}

/**
 * @brief 滚动显示文本函数
 * @param pos 文本显示的垂直位置坐标
 *
 * 该函数用于在指定位置创建并显示滚动文本，
 * 通过精灵图的方式实现文本的滚动效果
 */
void MyTftLcd::scrollTxt(int pos)
{
	// 创建精灵图对象，设置尺寸为148x24像素
	clkBanner.createSprite(148, 24);

	// 用背景色填充精灵图
	clkBanner.fillSprite(g_background_color);

	// 设置文本不自动换行
	clkBanner.setTextWrap(false);

	// 设置文本基准点为居中对齐
	clkBanner.setTextDatum(CC_DATUM);

	// 设置文本颜色为黑色，背景色为全局背景色
	clkBanner.setTextColor(TFT_BLACK, g_background_color);

	// 在精灵图上绘制当前索引对应的滚动文本，位置居中
	clkBanner.drawString(g_scroll_text[g_scroll_text_index], 74, pos + 14);

	// 将精灵图推送到屏幕指定位置(2,4)显示
	clkBanner.pushSprite(2, 4);
}

/**
 * @brief 显示横幅数据，在屏幕上滚动显示文本信息
 * @details 该函数控制横幅文本的显示和滚动切换，每3.5秒切换一次显示内容
 */
void MyTftLcd::showBannerData(void)
{
	static uint32_t m_prev_time = 0;

	// 检查是否到达切换时间间隔(3.5秒)
	if (millis() - m_prev_time > 3500) // 3.5秒切换一次
	{
		// 检查当前索引位置是否存在有效文本
		if (g_scroll_text[g_scroll_text_index])
		{
			// 初始化横幅显示参数
			clkBanner.setColorDepth(8);
			clkBanner.loadFont(TYPE_FONT);

			// 执行文本滚动动画，从位置20滚动到位置1
			for (int pos = 20; pos > 0; pos--)
			{
				this->scrollTxt(pos);
			}

			// 清理横幅资源
			clkBanner.deleteSprite();
			clkBanner.unloadFont();

			// 更新文本索引，实现循环显示
			if (g_scroll_text_index >= 5)
				g_scroll_text_index = 0; // 回第一个
			else
				g_scroll_text_index += 1; // 准备切换到下一个
		}
		m_prev_time = millis();
	}
}

/**
 * @brief 显示天气警告信息（温度或湿度）
 *
 * 该函数每隔5秒切换显示温度或湿度的图标及数值，并通过动画方式展示数值
 * 使用静态变量控制显示间隔与数据切换。支持两种状态：
 * - 状态1：显示温度图标和当前温度值
 * - 状态2：显示湿度图标和当前湿度值
 *
 * @note 本函数依赖于全局变量 g_temp、g_hum 和 g_background_color
 *       并使用了 TFT 屏幕相关的图形库接口
 */
void MyTftLcd::showWeatherWarning(void)
{
	static uint32_t m_prve_warn_time = 0; // 上次更新时间戳（毫秒）
	static byte m_data_count = 0;		  // 数据更新计数器，用于切换显示内容

	// 控制每5秒刷新一次显示内容
	if (millis() - m_prve_warn_time > 5000)
	{
		m_data_count++;

		// 设置字体颜色深度并加载字体
		clk.setColorDepth(8);
		clk.loadFont(TYPE_FONT);

		// 根据计数器选择要显示的内容
		switch (m_data_count)
		{
		case 1:
			// 显示温度图标和动态上升效果的温度值
			TJpgDec.drawJpg(165, 171, temperature, sizeof(temperature));
			for (int i = 20; i > 0; i--)
			{
				// 创建临时精灵图层绘制文本
				clk.createSprite(50, 32);
				clk.fillSprite(g_background_color);
				clk.setTextDatum(CC_DATUM);
				clk.setTextColor(TFT_BLACK, g_background_color);
				clk.drawString(this->g_temp + "℃", 25, i + 16);
				clk.pushSprite(188, 168);
				clk.deleteSprite();

				vTaskDelay(3); // 延迟以实现动画效果
			}
			break;

		case 2:
			// 显示湿度图标和动态上升效果的湿度值
			TJpgDec.drawJpg(165, 171, humidity, sizeof(humidity)); // 湿度图标
			for (int i = 20; i > 0; i--)
			{
				// 创建临时精灵图层绘制文本
				clk.createSprite(50, 32);
				clk.fillSprite(g_background_color);
				clk.setTextDatum(CC_DATUM);
				clk.setTextColor(TFT_BLACK, g_background_color);
				clk.drawString(this->g_hum, 25, i + 16);
				clk.pushSprite(188, 168);
				clk.deleteSprite();

				vTaskDelay(3); // 延迟以实现动画效果
			}

			m_data_count = 0; // 循环回第一个状态
			break;
		}

		m_prve_warn_time = millis(); // 更新上次执行时间

		clk.unloadFont(); // 卸载已加载的字体资源
	}
}

/**
 * @brief 在指定位置显示滚动按钮文本
 * @param pos 按钮在Y轴上的位置偏移量
 */
void MyTftLcd::buttonScrollTxt(int pos)
{
	// 创建按钮横幅精灵并设置其大小为240x40像素
	clkButtonBanner.createSprite(240, 40);

	// 填充精灵背景色
	clkButtonBanner.fillSprite(g_background_color);

	// 设置文本居中对齐
	clkButtonBanner.setTextDatum(CC_DATUM);

	// 设置文本颜色为黑色，背景色为全局背景色
	clkButtonBanner.setTextColor(TFT_BLACK, g_background_color);

	// 在指定位置绘制当前索引的滚动文本
	clkButtonBanner.drawString(g_button_scroll_text[g_button_scroll_text_index], 120, pos + 20);

	// 将精灵推送到屏幕坐标(0, 201)处显示
	clkButtonBanner.pushSprite(0, 201);
}

/**
 * @brief 按钮滚动横幅显示函数
 * @details 控制LCD屏幕上按钮横幅文本的滚动显示，每隔5秒切换到下一条文本消息
 */
void MyTftLcd::buttonScrollBanner(void)
{
	static uint32_t m_prve_button_time = 0;

	// 检查是否到达滚动间隔时间（5秒）
	if (millis() - m_prve_button_time > 5000)
	{
		// 检查当前索引位置是否存在有效的文本内容
		if (g_button_scroll_text[g_button_scroll_text_index])
		{
			// 加载字体并执行滚动动画
			clkButtonBanner.loadFont(TYPE_FONT);

			// 从右向左滚动显示文本（20个位置）
			for (int pos = 20; pos > 0; pos--)
			{
				this->buttonScrollTxt(pos);
			}

			// 清理字体和精灵资源
			clkButtonBanner.deleteSprite();
			clkButtonBanner.unloadFont();

			// 更新文本索引，实现循环显示（共8条消息，索引0-7）
			if (g_button_scroll_text_index >= 7)
				g_button_scroll_text_index = 0; // 回第一个
			else
				g_button_scroll_text_index += 1; // 准备切换到下一个
		}
		// 更新上次执行时间，用于下次间隔判断
		m_prve_button_time = millis();
	}
}

/**
 * @brief 在TFT LCD屏幕上显示动态图片（GIF效果）
 *
 * 根据全局变量 g_gif_mode 的值选择不同的动画序列进行播放，
 * 并根据设定的时间间隔更新帧索引以实现动画效果。
 * 支持多种动画模式：龙猫转圈、耍杂技、太空人、龙猫睡觉等。
 * 动画的播放位置会依据是否有气象预警信息而调整。
 *
 * @note 此函数应被周期性调用以维持动画播放
 */
void MyTftLcd::showGif(void)
{
	static int m_img_index = 0;		 // 当前播放到的动画帧索引
	static uint32_t m_prve_time = 0; // 上次刷新图像的时间戳
	int x, y = 94;					 // 图片在屏幕上的起始坐标
	uint32_t m_update_time = 0;		 // 每帧之间的更新时间间隔（毫秒）

	// 根据 g_gif_mode 设置动画播放的位置偏移量
	switch (myWebClass.g_warn_flag)
	{
	case 0:
		x = 90;
		break;
	case 1:
		if (g_gif_mode == 4)
		{
			x = 65;
			y = 85;
		}
		else if (g_gif_mode == 3)
		{
			x = 70;
			y = 94;
		}
		else if (g_gif_mode == 2)
		{
			x = 70;
			y = 86;
		}
		else if (g_gif_mode == 1)
		{
			x = 60;
			y = 94;
		}
		break;
	}

	// 设置不同动画模式下的帧率（更新时间）
	switch (g_gif_mode)
	{
	case 1:
		m_update_time = 100;
		break;
	case 2:
		m_update_time = 50;
		break;
	case 3:
		m_update_time = 100;
		break;
	case 4:
		m_update_time = 100;
		break;
	}

	// 判断是否到了下一帧更新时间，并递增帧索引
	if (millis() - m_prve_time >= m_update_time)
	{
		m_img_index++;
		m_prve_time = millis();
	}

	// 龙猫转圈动画（共80帧）
	if (g_gif_mode == 1)
	{
		switch (m_img_index)
		{
		case 1:
			TJpgDec.drawJpg(x, y, img_circle_00, sizeof(img_circle_00));
			break;
		case 2:
			TJpgDec.drawJpg(x, y, img_circle_01, sizeof(img_circle_01));
			break;
		case 3:
			TJpgDec.drawJpg(x, y, img_circle_02, sizeof(img_circle_02));
			break;
		case 4:
			TJpgDec.drawJpg(x, y, img_circle_03, sizeof(img_circle_03));
			break;
		case 5:
			TJpgDec.drawJpg(x, y, img_circle_04, sizeof(img_circle_04));
			break;
		case 6:
			TJpgDec.drawJpg(x, y, img_circle_05, sizeof(img_circle_05));
			break;
		case 7:
			TJpgDec.drawJpg(x, y, img_circle_06, sizeof(img_circle_06));
			break;
		case 8:
			TJpgDec.drawJpg(x, y, img_circle_07, sizeof(img_circle_07));
			break;
		case 9:
			TJpgDec.drawJpg(x, y, img_circle_08, sizeof(img_circle_08));
			break;
		case 10:
			TJpgDec.drawJpg(x, y, img_circle_09, sizeof(img_circle_09));
			break;
		case 11:
			TJpgDec.drawJpg(x, y, img_circle_10, sizeof(img_circle_10));
			break;
		case 12:
			TJpgDec.drawJpg(x, y, img_circle_11, sizeof(img_circle_11));
			break;
		case 13:
			TJpgDec.drawJpg(x, y, img_circle_12, sizeof(img_circle_12));
			break;
		case 14:
			TJpgDec.drawJpg(x, y, img_circle_13, sizeof(img_circle_13));
			break;
		case 15:
			TJpgDec.drawJpg(x, y, img_circle_14, sizeof(img_circle_14));
			break;
		case 16:
			TJpgDec.drawJpg(x, y, img_circle_15, sizeof(img_circle_15));
			break;
		case 17:
			TJpgDec.drawJpg(x, y, img_circle_16, sizeof(img_circle_16));
			break;
		case 18:
			TJpgDec.drawJpg(x, y, img_circle_17, sizeof(img_circle_17));
			break;
		case 19:
			TJpgDec.drawJpg(x, y, img_circle_18, sizeof(img_circle_18));
			break;
		case 20:
			TJpgDec.drawJpg(x, y, img_circle_19, sizeof(img_circle_19));
			break;
		case 21:
			TJpgDec.drawJpg(x, y, img_circle_20, sizeof(img_circle_20));
			break;
		case 22:
			TJpgDec.drawJpg(x, y, img_circle_21, sizeof(img_circle_21));
			break;
		case 23:
			TJpgDec.drawJpg(x, y, img_circle_22, sizeof(img_circle_22));
			break;
		case 24:
			TJpgDec.drawJpg(x, y, img_circle_23, sizeof(img_circle_23));
			break;
		case 25:
			TJpgDec.drawJpg(x, y, img_circle_24, sizeof(img_circle_24));
			break;
		case 26:
			TJpgDec.drawJpg(x, y, img_circle_25, sizeof(img_circle_25));
			break;
		case 27:
			TJpgDec.drawJpg(x, y, img_circle_26, sizeof(img_circle_26));
			break;
		case 28:
			TJpgDec.drawJpg(x, y, img_circle_27, sizeof(img_circle_27));
			break;
		case 29:
			TJpgDec.drawJpg(x, y, img_circle_28, sizeof(img_circle_28));
			break;
		case 30:
			TJpgDec.drawJpg(x, y, img_circle_29, sizeof(img_circle_29));
			break;
		case 31:
			TJpgDec.drawJpg(x, y, img_circle_30, sizeof(img_circle_30));
			break;
		case 32:
			TJpgDec.drawJpg(x, y, img_circle_31, sizeof(img_circle_31));
			break;
		case 33:
			TJpgDec.drawJpg(x, y, img_circle_32, sizeof(img_circle_32));
			break;
		case 34:
			TJpgDec.drawJpg(x, y, img_circle_33, sizeof(img_circle_33));
			break;
		case 35:
			TJpgDec.drawJpg(x, y, img_circle_34, sizeof(img_circle_34));
			break;
		case 36:
			TJpgDec.drawJpg(x, y, img_circle_35, sizeof(img_circle_35));
			break;
		case 37:
			TJpgDec.drawJpg(x, y, img_circle_36, sizeof(img_circle_36));
			break;
		case 38:
			TJpgDec.drawJpg(x, y, img_circle_37, sizeof(img_circle_37));
			break;
		case 39:
			TJpgDec.drawJpg(x, y, img_circle_38, sizeof(img_circle_38));
			break;
		case 40:
			TJpgDec.drawJpg(x, y, img_circle_39, sizeof(img_circle_39));
			break;
		case 41:
			TJpgDec.drawJpg(x, y, img_circle_40, sizeof(img_circle_40));
			break;
		case 42:
			TJpgDec.drawJpg(x, y, img_circle_41, sizeof(img_circle_41));
			break;
		case 43:
			TJpgDec.drawJpg(x, y, img_circle_42, sizeof(img_circle_42));
			break;
		case 44:
			TJpgDec.drawJpg(x, y, img_circle_43, sizeof(img_circle_43));
			break;
		case 45:
			TJpgDec.drawJpg(x, y, img_circle_44, sizeof(img_circle_44));
			break;
		case 46:
			TJpgDec.drawJpg(x, y, img_circle_45, sizeof(img_circle_45));
			break;
		case 47:
			TJpgDec.drawJpg(x, y, img_circle_46, sizeof(img_circle_46));
			break;
		case 48:
			TJpgDec.drawJpg(x, y, img_circle_47, sizeof(img_circle_47));
			break;
		case 49:
			TJpgDec.drawJpg(x, y, img_circle_48, sizeof(img_circle_48));
			break;
		case 50:
			TJpgDec.drawJpg(x, y, img_circle_49, sizeof(img_circle_49));
			break;
		case 51:
			TJpgDec.drawJpg(x, y, img_circle_50, sizeof(img_circle_50));
			break;
		case 52:
			TJpgDec.drawJpg(x, y, img_circle_51, sizeof(img_circle_51));
			break;
		case 53:
			TJpgDec.drawJpg(x, y, img_circle_52, sizeof(img_circle_52));
			break;
		case 54:
			TJpgDec.drawJpg(x, y, img_circle_53, sizeof(img_circle_53));
			break;
		case 55:
			TJpgDec.drawJpg(x, y, img_circle_54, sizeof(img_circle_54));
			break;
		case 56:
			TJpgDec.drawJpg(x, y, img_circle_55, sizeof(img_circle_55));
			break;
		case 57:
			TJpgDec.drawJpg(x, y, img_circle_56, sizeof(img_circle_56));
			break;
		case 58:
			TJpgDec.drawJpg(x, y, img_circle_57, sizeof(img_circle_57));
			break;
		case 59:
			TJpgDec.drawJpg(x, y, img_circle_58, sizeof(img_circle_58));
			break;
		case 60:
			TJpgDec.drawJpg(x, y, img_circle_59, sizeof(img_circle_59));
			break;
		case 61:
			TJpgDec.drawJpg(x, y, img_circle_60, sizeof(img_circle_60));
			break;
		case 62:
			TJpgDec.drawJpg(x, y, img_circle_61, sizeof(img_circle_61));
			break;
		case 63:
			TJpgDec.drawJpg(x, y, img_circle_62, sizeof(img_circle_62));
			break;
		case 64:
			TJpgDec.drawJpg(x, y, img_circle_63, sizeof(img_circle_63));
			break;
		case 65:
			TJpgDec.drawJpg(x, y, img_circle_64, sizeof(img_circle_64));
			break;
		case 66:
			TJpgDec.drawJpg(x, y, img_circle_65, sizeof(img_circle_65));
			break;
		case 67:
			TJpgDec.drawJpg(x, y, img_circle_66, sizeof(img_circle_66));
			break;
		case 68:
			TJpgDec.drawJpg(x, y, img_circle_67, sizeof(img_circle_67));
			break;
		case 69:
			TJpgDec.drawJpg(x, y, img_circle_68, sizeof(img_circle_68));
			break;
		case 70:
			TJpgDec.drawJpg(x, y, img_circle_69, sizeof(img_circle_69));
			break;
		case 71:
			TJpgDec.drawJpg(x, y, img_circle_70, sizeof(img_circle_70));
			break;
		case 72:
			TJpgDec.drawJpg(x, y, img_circle_71, sizeof(img_circle_71));
			break;
		case 73:
			TJpgDec.drawJpg(x, y, img_circle_72, sizeof(img_circle_72));
			break;
		case 74:
			TJpgDec.drawJpg(x, y, img_circle_73, sizeof(img_circle_73));
			break;
		case 75:
			TJpgDec.drawJpg(x, y, img_circle_74, sizeof(img_circle_74));
			break;
		case 76:
			TJpgDec.drawJpg(x, y, img_circle_75, sizeof(img_circle_75));
			break;
		case 77:
			TJpgDec.drawJpg(x, y, img_circle_76, sizeof(img_circle_76));
			break;
		case 78:
			TJpgDec.drawJpg(x, y, img_circle_77, sizeof(img_circle_77));
			break;
		case 79:
			TJpgDec.drawJpg(x, y, img_circle_78, sizeof(img_circle_78));
			break;
		case 80:
			TJpgDec.drawJpg(x, y, img_circle_79, sizeof(img_circle_79));
			m_img_index = 1; // 循环播放
			break;
		}
	}
	// 耍杂技动画（共36帧）
	else if (g_gif_mode == 2)
	{
		y = 86;
		switch (m_img_index)
		{
		case 1:
			TJpgDec.drawJpg(x, y, img_play_00_61x80, sizeof(img_play_00_61x80));
			break;
		case 2:
			TJpgDec.drawJpg(x, y, img_play_01_61x80, sizeof(img_play_01_61x80));
			break;
		case 3:
			TJpgDec.drawJpg(x, y, img_play_02_61x80, sizeof(img_play_02_61x80));
			break;
		case 4:
			TJpgDec.drawJpg(x, y, img_play_03_61x80, sizeof(img_play_03_61x80));
			break;
		case 5:
			TJpgDec.drawJpg(x, y, img_play_04_61x80, sizeof(img_play_04_61x80));
			break;
		case 6:
			TJpgDec.drawJpg(x, y, img_play_05_61x80, sizeof(img_play_05_61x80));
			break;
		case 7:
			TJpgDec.drawJpg(x, y, img_play_06_61x80, sizeof(img_play_06_61x80));
			break;
		case 8:
			TJpgDec.drawJpg(x, y, img_play_07_61x80, sizeof(img_play_07_61x80));
			break;
		case 9:
			TJpgDec.drawJpg(x, y, img_play_08_61x80, sizeof(img_play_08_61x80));
			break;
		case 10:
			TJpgDec.drawJpg(x, y, img_play_09_61x80, sizeof(img_play_09_61x80));
			break;
		case 11:
			TJpgDec.drawJpg(x, y, img_play_10_61x80, sizeof(img_play_10_61x80));
			break;
		case 12:
			TJpgDec.drawJpg(x, y, img_play_11_61x80, sizeof(img_play_11_61x80));
			break;
		case 13:
			TJpgDec.drawJpg(x, y, img_play_12_61x80, sizeof(img_play_12_61x80));
			break;
		case 14:
			TJpgDec.drawJpg(x, y, img_play_13_61x80, sizeof(img_play_13_61x80));
			break;
		case 15:
			TJpgDec.drawJpg(x, y, img_play_14_61x80, sizeof(img_play_14_61x80));
			break;
		case 16:
			TJpgDec.drawJpg(x, y, img_play_15_61x80, sizeof(img_play_15_61x80));
			break;
		case 17:
			TJpgDec.drawJpg(x, y, img_play_16_61x80, sizeof(img_play_16_61x80));
			break;
		case 18:
			TJpgDec.drawJpg(x, y, img_play_17_61x80, sizeof(img_play_17_61x80));
			break;
		case 19:
			TJpgDec.drawJpg(x, y, img_play_18_61x80, sizeof(img_play_18_61x80));
			break;
		case 20:
			TJpgDec.drawJpg(x, y, img_play_19_61x80, sizeof(img_play_19_61x80));
			break;
		case 21:
			TJpgDec.drawJpg(x, y, img_play_20_61x80, sizeof(img_play_20_61x80));
			break;
		case 22:
			TJpgDec.drawJpg(x, y, img_play_21_61x80, sizeof(img_play_21_61x80));
			break;
		case 23:
			TJpgDec.drawJpg(x, y, img_play_22_61x80, sizeof(img_play_22_61x80));
			break;
		case 24:
			TJpgDec.drawJpg(x, y, img_play_23_61x80, sizeof(img_play_23_61x80));
			break;
		case 25:
			TJpgDec.drawJpg(x, y, img_play_24_61x80, sizeof(img_play_24_61x80));
			break;
		case 26:
			TJpgDec.drawJpg(x, y, img_play_25_61x80, sizeof(img_play_25_61x80));
			break;
		case 27:
			TJpgDec.drawJpg(x, y, img_play_26_61x80, sizeof(img_play_26_61x80));
			break;
		case 28:
			TJpgDec.drawJpg(x, y, img_play_27_61x80, sizeof(img_play_27_61x80));
			break;
		case 29:
			TJpgDec.drawJpg(x, y, img_play_28_61x80, sizeof(img_play_28_61x80));
			break;
		case 30:
			TJpgDec.drawJpg(x, y, img_play_29_61x80, sizeof(img_play_29_61x80));
			break;
		case 31:
			TJpgDec.drawJpg(x, y, img_play_30_61x80, sizeof(img_play_30_61x80));
			break;
		case 32:
			TJpgDec.drawJpg(x, y, img_play_31_61x80, sizeof(img_play_31_61x80));
			break;
		case 33:
			TJpgDec.drawJpg(x, y, img_play_32_61x80, sizeof(img_play_32_61x80));
			break;
		case 34:
			TJpgDec.drawJpg(x, y, img_play_33_61x80, sizeof(img_play_33_61x80));
			break;
		case 35:
			TJpgDec.drawJpg(x, y, img_play_34_61x80, sizeof(img_play_34_61x80));
			break;
		case 36:
			TJpgDec.drawJpg(x, y, img_play_35_61x80, sizeof(img_play_35_61x80));
			m_img_index = 1; // 循环播放
			break;
		}
	}
	// 太空人动画（共10帧）
	else if (g_gif_mode == 3)
	{
		switch (m_img_index)
		{
		case 1:
			TJpgDec.drawJpg(x, y, img_spaceman_00, sizeof(img_spaceman_00));
			break;
		case 2:
			TJpgDec.drawJpg(x, y, img_spaceman_01, sizeof(img_spaceman_01));
			break;
		case 3:
			TJpgDec.drawJpg(x, y, img_spaceman_02, sizeof(img_spaceman_02));
			break;
		case 4:
			TJpgDec.drawJpg(x, y, img_spaceman_03, sizeof(img_spaceman_03));
			break;
		case 5:
			TJpgDec.drawJpg(x, y, img_spaceman_04, sizeof(img_spaceman_04));
			break;
		case 6:
			TJpgDec.drawJpg(x, y, img_spaceman_05, sizeof(img_spaceman_05));
			break;
		case 7:
			TJpgDec.drawJpg(x, y, img_spaceman_06, sizeof(img_spaceman_06));
			break;
		case 8:
			TJpgDec.drawJpg(x, y, img_spaceman_07, sizeof(img_spaceman_07));
			break;
		case 9:
			TJpgDec.drawJpg(x, y, img_spaceman_08, sizeof(img_spaceman_08));
			break;
		case 10:
			TJpgDec.drawJpg(x, y, img_spaceman_09, sizeof(img_spaceman_09));
			m_img_index = 1; // 循环播放
			break;
		}
	}
	// 龙猫睡觉动画（共55帧）
	else if (g_gif_mode == 4)
	{
		y = 85;
		switch (m_img_index)
		{
		case 1:
			TJpgDec.drawJpg(x, y, img_sleep_00_71x80, sizeof(img_sleep_00_71x80));
			break;
		case 2:
			TJpgDec.drawJpg(x, y, img_sleep_01_71x80, sizeof(img_sleep_01_71x80));
			break;
		case 3:
			TJpgDec.drawJpg(x, y, img_sleep_02_71x80, sizeof(img_sleep_02_71x80));
			break;
		case 4:
			TJpgDec.drawJpg(x, y, img_sleep_03_71x80, sizeof(img_sleep_03_71x80));
			break;
		case 5:
			TJpgDec.drawJpg(x, y, img_sleep_04_71x80, sizeof(img_sleep_04_71x80));
			break;
		case 6:
			TJpgDec.drawJpg(x, y, img_sleep_05_71x80, sizeof(img_sleep_05_71x80));
			break;
		case 7:
			TJpgDec.drawJpg(x, y, img_sleep_06_71x80, sizeof(img_sleep_06_71x80));
			break;
		case 8:
			TJpgDec.drawJpg(x, y, img_sleep_07_71x80, sizeof(img_sleep_07_71x80));
			break;
		case 9:
			TJpgDec.drawJpg(x, y, img_sleep_08_71x80, sizeof(img_sleep_08_71x80));
			break;
		case 10:
			TJpgDec.drawJpg(x, y, img_sleep_09_71x80, sizeof(img_sleep_09_71x80));
			break;
		case 11:
			TJpgDec.drawJpg(x, y, img_sleep_10_71x80, sizeof(img_sleep_10_71x80));
			break;
		case 12:
			TJpgDec.drawJpg(x, y, img_sleep_11_71x80, sizeof(img_sleep_11_71x80));
			break;
		case 13:
			TJpgDec.drawJpg(x, y, img_sleep_12_71x80, sizeof(img_sleep_12_71x80));
			break;
		case 14:
			TJpgDec.drawJpg(x, y, img_sleep_13_71x80, sizeof(img_sleep_13_71x80));
			break;
		case 15:
			TJpgDec.drawJpg(x, y, img_sleep_14_71x80, sizeof(img_sleep_14_71x80));
			break;
		case 16:
			TJpgDec.drawJpg(x, y, img_sleep_15_71x80, sizeof(img_sleep_15_71x80));
			break;
		case 17:
			TJpgDec.drawJpg(x, y, img_sleep_16_71x80, sizeof(img_sleep_16_71x80));
			break;
		case 18:
			TJpgDec.drawJpg(x, y, img_sleep_17_71x80, sizeof(img_sleep_17_71x80));
			break;
		case 19:
			TJpgDec.drawJpg(x, y, img_sleep_18_71x80, sizeof(img_sleep_18_71x80));
			break;
		case 20:
			TJpgDec.drawJpg(x, y, img_sleep_19_71x80, sizeof(img_sleep_19_71x80));
			break;
		case 21:
			TJpgDec.drawJpg(x, y, img_sleep_20_71x80, sizeof(img_sleep_20_71x80));
			break;
		case 22:
			TJpgDec.drawJpg(x, y, img_sleep_21_71x80, sizeof(img_sleep_21_71x80));
			break;
		case 23:
			TJpgDec.drawJpg(x, y, img_sleep_22_71x80, sizeof(img_sleep_22_71x80));
			break;
		case 24:
			TJpgDec.drawJpg(x, y, img_sleep_23_71x80, sizeof(img_sleep_23_71x80));
			break;
		case 25:
			TJpgDec.drawJpg(x, y, img_sleep_24_71x80, sizeof(img_sleep_24_71x80));
			break;
		case 26:
			TJpgDec.drawJpg(x, y, img_sleep_25_71x80, sizeof(img_sleep_25_71x80));
			break;
		case 27:
			TJpgDec.drawJpg(x, y, img_sleep_26_71x80, sizeof(img_sleep_26_71x80));
			break;
		case 28:
			TJpgDec.drawJpg(x, y, img_sleep_27_71x80, sizeof(img_sleep_27_71x80));
			break;
		case 29:
			TJpgDec.drawJpg(x, y, img_sleep_28_71x80, sizeof(img_sleep_28_71x80));
			break;
		case 30:
			TJpgDec.drawJpg(x, y, img_sleep_29_71x80, sizeof(img_sleep_29_71x80));
			break;
		case 31:
			TJpgDec.drawJpg(x, y, img_sleep_30_71x80, sizeof(img_sleep_30_71x80));
			break;
		case 32:
			TJpgDec.drawJpg(x, y, img_sleep_31_71x80, sizeof(img_sleep_31_71x80));
			break;
		case 33:
			TJpgDec.drawJpg(x, y, img_sleep_32_71x80, sizeof(img_sleep_32_71x80));
			break;
		case 34:
			TJpgDec.drawJpg(x, y, img_sleep_33_71x80, sizeof(img_sleep_33_71x80));
			break;
		case 35:
			TJpgDec.drawJpg(x, y, img_sleep_34_71x80, sizeof(img_sleep_34_71x80));
			break;
		case 36:
			TJpgDec.drawJpg(x, y, img_sleep_35_71x80, sizeof(img_sleep_35_71x80));
			break;
		case 37:
			TJpgDec.drawJpg(x, y, img_sleep_36_71x80, sizeof(img_sleep_36_71x80));
			break;
		case 38:
			TJpgDec.drawJpg(x, y, img_sleep_37_71x80, sizeof(img_sleep_37_71x80));
			break;
		case 39:
			TJpgDec.drawJpg(x, y, img_sleep_38_71x80, sizeof(img_sleep_38_71x80));
			break;
		case 40:
			TJpgDec.drawJpg(x, y, img_sleep_39_71x80, sizeof(img_sleep_39_71x80));
			break;
		case 41:
			TJpgDec.drawJpg(x, y, img_sleep_40_71x80, sizeof(img_sleep_40_71x80));
			break;
		case 42:
			TJpgDec.drawJpg(x, y, img_sleep_41_71x80, sizeof(img_sleep_41_71x80));
			break;
		case 43:
			TJpgDec.drawJpg(x, y, img_sleep_42_71x80, sizeof(img_sleep_42_71x80));
			break;
		case 44:
			TJpgDec.drawJpg(x, y, img_sleep_43_71x80, sizeof(img_sleep_43_71x80));
			break;
		case 45:
			TJpgDec.drawJpg(x, y, img_sleep_44_71x80, sizeof(img_sleep_44_71x80));
			break;
		case 46:
			TJpgDec.drawJpg(x, y, img_sleep_45_71x80, sizeof(img_sleep_45_71x80));
			break;
		case 47:
			TJpgDec.drawJpg(x, y, img_sleep_46_71x80, sizeof(img_sleep_46_71x80));
			break;
		case 48:
			TJpgDec.drawJpg(x, y, img_sleep_47_71x80, sizeof(img_sleep_47_71x80));
			break;
		case 49:
			TJpgDec.drawJpg(x, y, img_sleep_48_71x80, sizeof(img_sleep_48_71x80));
			break;
		case 50:
			TJpgDec.drawJpg(x, y, img_sleep_49_71x80, sizeof(img_sleep_49_71x80));
			break;
		case 51:
			TJpgDec.drawJpg(x, y, img_sleep_50_71x80, sizeof(img_sleep_50_71x80));
			break;
		case 52:
			TJpgDec.drawJpg(x, y, img_sleep_51_71x80, sizeof(img_sleep_51_71x80));
			break;
		case 53:
			TJpgDec.drawJpg(x, y, img_sleep_52_71x80, sizeof(img_sleep_52_71x80));
			break;
		case 54:
			TJpgDec.drawJpg(x, y, img_sleep_53_71x80, sizeof(img_sleep_53_71x80));
			break;
		case 55:
			TJpgDec.drawJpg(x, y, img_sleep_54_71x80, sizeof(img_sleep_54_71x80));
			m_img_index = 1; // 循环播放
			break;
		}
	}
}

// 屏幕显示数据
void MyTftLcd::showClockData(const String &string)
{
	// 加载字体并创建精灵用于屏幕绘制
	clk.loadFont(TYPE_FONT);
	clk.createSprite(240, 80);						 // 创建一个宽240高80的绘图区域
	clk.setTextDatum(CC_DATUM);						 // 设置文本对齐方式为中心对齐
	clk.setTextColor(TFT_WHITE, g_background_color); // 设置文字颜色与背景色

	clk.drawString(string, 120, 40);

	// 将精灵内容推送到屏幕指定位置并清理资源
	clk.pushSprite(0, 80);
	clk.deleteSprite();
	clk.unloadFont(); // 释放已加载字体
}
