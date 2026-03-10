#ifndef __MY_CONFIG_H__
#define __MY_CONFIG_H__

#include <Arduino.h>

#include <stdint.h>
#include <WiFi.h>

#include <EEPROM.h>
#include <TimeLib.h>
#include <TJpg_Decoder.h> // JPEG 硬件解码库

#define SerialBaudConfig 115200

#define WS2812_ON 1

/**
 * 屏幕配置
 * #define ST7789_DRIVER
 *
 * #define TFT_WIDTH  240 // ST7789 240 x 240 and 240 x 320
 * #define TFT_HEIGHT 240 // ST7789 240 x 240
 *
 * #define TFT_MOSI 8 // In some display driver board, it might be written as "SDA" and so on.
 * #define TFT_SCLK 9
 * #define TFT_CS   10  // Chip select control pin
 * #define TFT_DC   11  // Data Command control pin
 * #define TFT_RST  7  // Reset pin (could connect to Arduino RESET pin)
 * //#define TFT_BL   12  // LED back-light
 */

/*
#define SUN_PIN 4
#define WS2812_PIN 5
#define BUTTON_PIN 6
#define LCDK_PIN 12
*/

#define SUN_PIN 2
#define WS2812_PIN 6
#define LCDK_PIN 12

#define BMA_PIN 13
#define BMB_PIN 21
#define BMSW_PIN 14

#define KEY_ON LOW
#define KEY_OFF HIGH

class myConfig
{
public:
	void init(void);

	String disposeHourData(int digits);
	String monthDay(void);
	String week(void);
	String hourMinute(void);

	void setEspRes(void);
};
extern myConfig myConfigClass;

struct WifiStruct
{
	String ssid;	   // 名称
	String psw;		   // 密码
	wifi_mode_t mode;  // 模式
	IPAddress ip;	   // IP
	IPAddress gateway; // 网关
	IPAddress subnet;  // 子网掩码
};
extern WifiStruct wifiConfig;

extern String g_city_code;

extern bool g_auto_bright;
extern bool g_ad_flag;

extern const byte g_dns_port;
extern uint16_t g_udp_port;

extern const char g_ntp_server[];
extern const int g_time_zone;

extern byte g_NTP_sync_time;
extern byte g_weather_time;

#endif
