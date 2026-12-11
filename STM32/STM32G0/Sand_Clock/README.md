# 赛博沙漏 STM32 版

根据翻转方向在 LED 点阵上显示沙粒流动，模拟沙漏。

| 项目资料 | 说明 |
| --- | --- |
| 主控 | STM32G030F6Px（个人版） |
| 开发环境 | STM32CubeMX + Keil MDK。个人版另有待验证的 PlatformIO 配置 |
| 当前进度 | 已归档原项目资料。STM32G030 个人版已完整复刻实现。 |

## 工程入口

| 目录 | 项目说明 | 开发环境与入口 |
| --- | --- | --- |
| [Source_code](Source_code/) | 原版资料归档，含沙漏相关固件、点阵驱动资料和 3D 文件。 | 参考 [带声音版 CubeMX 配置](Source_code/ShaLou_sound/ShaLou_sound.ioc)和[带声音版 Keil 工程](Source_code/ShaLou_sound/MDK-ARM/ShaLou_sound.uvprojx)。 |
| [STM32G030](STM32G030/) | 个人复刻 V1.0，已实现沙粒流动与电子沙漏功能。 | [CubeMX 配置](STM32G030/STM32G030.ioc)、[Keil 工程](STM32G030/MDK-ARM/STM32G030.uvprojx) |

个人版的 CubeMX 和 Keil 工程均使用 STM32G030F6Px。[PlatformIO 配置](STM32G030/platformio.ini)当前引用 `disco_g031j6`，实际可用性待验证。

## 来源

参考 daodaochu 的《赛博沙漏STM32版（完全开源）》。[嘉立创开源项目](https://oshwhub.com/daodaochu/Cyber-Leak-STM32-Edition)
