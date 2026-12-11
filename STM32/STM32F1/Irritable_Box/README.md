# 暴躁的盒子

拨动开关后，舵机带动盒盖和拨杆，尝试拨回开关。

| 项目资料 | 说明 |
| --- | --- |
| 主控 | STM32F103C8T6 |
| 开发环境 | 原版为 Keil MDK。个人版提供 STM32CubeMX、Keil MDK 和 VS Code + PlatformIO（STM32Cube）配置 |
| 当前进度 | 已归档原项目资料。个人复刻版的舵机带不动开关，项目暂搁置。 |

## 工程入口

| 目录 | 项目说明 | 开发环境与入口 |
| --- | --- | --- |
| [Source_code](Source_code/) | 原版资料归档，含舵机驱动板的固件、物料表和 3D 打印资料。 | Keil MDK，[原版工程](Source_code/源码%26固件v1.2/project.uvprojx) |
| [Box](Box/) | 个人复刻 V1.0，机械动作遇到舵机带不动开关的问题。 | [CubeMX](Box/Box.ioc)、[Keil MDK](Box/MDK-ARM/Box.uvprojx)、[PlatformIO](Box/platformio.ini) |

## 来源

原项目按现有资料记录为 GU_GU。《暴躁的盒子》在所给硬创社页面上的发布账号显示为 Bone，两者关系待确认。[硬创社项目页](https://www.jlc-ycs.com/platform/detail/c0d3655caa0545329fbd286dfca549b0)
