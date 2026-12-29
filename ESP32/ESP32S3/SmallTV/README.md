# ESP32-S3 桌面小电视

当前大屏版为 **V4 BigLCD**，源码中的固件版本为 **4.2.0**。先看 [V4 工程简述](SmallTV_V4_BigLCD/code/工程简述.md)，再用 PlatformIO 打开 [SmallTV_V4_BigLCD/code](SmallTV_V4_BigLCD/code/)。

## 各代工程

| 代次 | 使用说明 | PlatformIO 配置 | 主要功能 |
| --- | --- | --- | --- |
| V1 | [按键版](SmallTV_V1_Key/README.md) | [SmallTV_V1_Key](SmallTV_V1_Key/platformio.ini) | 开机按住 SW1 选菜单，显示天气、时间和动画 |
| V2 | [编码器版](SmallTV_V2_Encoder/README.md) | [SmallTV_V2_Encoder](SmallTV_V2_Encoder/platformio.ini) | 旋转选项、按下确认，彩灯提示联网状态 |
| V3 | [双机互动版](SmallTV_V3_Love/README.md) | [SmallTV_V3_Love](SmallTV_V3_Love/platformio.ini) | 四款水墨时钟、双机配对、心意卡片和互动灯光 |
| V4 | [大屏版](SmallTV_V4_BigLCD/code/README.md) | [SmallTV_V4_BigLCD/code](SmallTV_V4_BigLCD/code/platformio.ini) | 320 × 240 横屏、五款主题、室内温湿度、自动调光、宠物和游戏 |

## 版本记录

V1～V4 表示工程目录代次。旧表中按键版的 V1.0、编码器版的 V1.1 沿用原记录。V4 固件版本以 [device.h](SmallTV_V4_BigLCD/code/config/device.h) 的 `SMALLTV_VERSION` 为准。

[版本管理表](版本管理.xlsx) 汇总四代工程的目录、版本和主要功能。

## 来源

参考 xutoubee 的 [ESP32桌面小电视_CH340K](https://oshwhub.com/xmz0916/esp32-desktop-tv)。
