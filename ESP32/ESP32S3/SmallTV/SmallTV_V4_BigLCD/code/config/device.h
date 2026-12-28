#pragma once
#include <stdint.h>

// V4 主板和本机选项。屏幕 SPI 接线在 platformio.ini 中配置。
#define SMALLTV_VERSION "4.2.0"
// 定版默认关闭应用串口和性能采样，排障可用 -DTV_DIAGNOSTICS=1。
#ifndef TV_DIAGNOSTICS
#define TV_DIAGNOSTICS 0
#endif

#define WS2812_ON 1
constexpr int bootImageSeconds = 2; // 选定桌面后全屏显示合照，设为 0 跳过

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

constexpr int timeZoneHours = 8;
constexpr uint8_t weatherMinutes = 30;

// 夜间纯黑床头夜钟：22:00 ~ 07:00 自动进入，操作唤醒后静止 60 秒自动回睡
constexpr bool nightModeEnabled = true;
constexpr uint8_t nightStartHour = 22;
constexpr uint8_t nightEndHour = 7;
constexpr uint32_t nightIdleMs = 60000;
constexpr uint8_t nightBacklightMax = 28; // 夜间床头模式最高背光（0~255）

// 上下班与节假日倒计时默认配置（页面内可旋钮调节下班时间与男女形象并写入 NVS）
constexpr uint8_t workStartHour = 8;
constexpr uint8_t workStartMinute = 30;
constexpr uint8_t defaultOffWorkHour = 17;
constexpr uint8_t defaultOffWorkMinute = 30;
// 默认形象按配对身份分配，A 男生、B 女生。倒计时选角按身份分别保存。

// LVGL 菜单与主页面共用的上下滑动时间，单位 ms。
constexpr uint16_t pageSlideMs = 205;
constexpr uint16_t fastSlideMs = 115;
constexpr uint16_t nightColonMs = 500;
