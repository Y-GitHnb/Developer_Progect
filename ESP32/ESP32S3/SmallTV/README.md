# ESP32 桌面小电视（ESP32-S3 改版）

桌面小电视，提供按键和编码器两种菜单交互。

| 项目资料 | 说明 |
| --- | --- |
| 主控 | ESP32-S3，16 MB Flash |
| 开发环境 | VS Code + PlatformIO，Arduino 框架，构建环境 esp32-s3-devkitm-1 |
| 当前进度 | 已修改参考设计的电路板和代码，并实现桌面小电视功能。 |

## 工程入口

| 版本 | 工程入口 | 说明 |
| --- | --- | --- |
| V1.0 | [按键版使用说明](SmallTV_Key/README.md) · [工程配置](SmallTV_Key/platformio.ini) | 开机按住 SW1，看到目标选项时松手。 |
| V1.1 | [编码器版使用说明](SmallTV_Encoder/README.md) · [工程配置](SmallTV_Encoder/platformio.ini) | 开机倒计时内按下旋钮，旋转选项，再按一次确认。 |

版本表另有 `SmallTV_Lovers V2.0` 的情侣菜单记录。该目录的实际存放位置待确认。

## 来源

参考 xutoubee 的《ESP32桌面小电视_CH340K》。[嘉立创开源项目](https://oshwhub.com/xmz0916/esp32-desktop-tv)
