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
constexpr int bootImageSeconds = 4;

// V4：SW2 直接接 EN，GPIO6 仅用于 RGB。
constexpr int sensorSda = 4;
constexpr int sensorScl = 5;
constexpr int buzzerPin = 1;
constexpr int buzzerChannel = 2;
constexpr bool keySound = true;
constexpr int lcdRotation = 3; // V4 实物横屏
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

	String monthDay(void);
	String week(void);

	void beep();
	void updateSound();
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

extern const int g_time_zone;

extern byte g_weather_time;

#endif
