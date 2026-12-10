# Developer_Progect

个人 DIY 电子项目仓库。按用途找作品，也可以在表里搜索芯片型号。点击工程名进入对应目录。

## 工程索引

| 用途 | 工程 | 芯片 |
| --- | --- | --- |
| 桌面显示 | [SmallTV（ESP32）](ESP32/ESP32/SmallTV/) · [SmallTV（ESP32-S3）](ESP32/ESP32S3/SmallTV/) | ESP32、ESP32-S3 |
| 桌面显示 | [Sand_Clock（电子沙漏）](STM32/STM32G0/Sand_Clock/) | STM32G0 |
| 灯光与装饰 | [FLIP_Water（灯板水波效果）](ESP32/ESP32S3/FLIP_Water/) | ESP32-S3 |
| 灯光与装饰 | [Horse（马年 LED 灯环）](STC/STC8/Horse/) | STC8 |
| 飞行与控制 | [Mini_UAV（迷你无人机）](ESP32/ESP32/Mini_UAV/) | ESP32 |
| 传感与交互 | [Infrared（红外）](STM32/STM32F1/Infrared/) | STM32F1 |
| 传感与交互 | [Cap_touch（电容触摸）](STM32/STM32F4/Cap_touch/) | STM32F4 |
| 机构与装置 | [Irritable_Box](STM32/STM32F1/Irritable_Box/) | STM32F1 |
| 机构与装置 | [lock（电子锁）](STM32/STM32F1/lock/) | STM32F1 |

SmallTV 的 ESP32-S3 版包含[编码器版](ESP32/ESP32S3/SmallTV/SmallTV_Encoder/)、[按键版](ESP32/ESP32S3/SmallTV/SmallTV_Key/)和[测试工程](ESP32/ESP32S3/SmallTV/SmallTV_test/)。

## 项目计划

| 方向 | 备注 |
| --- | --- |
| 小无人机后续项目 | 可以从现有的 [Mini_UAV](ESP32/ESP32/Mini_UAV/) 项目查阅资料，后续目标待定。 |
| 磁悬浮 | 构想阶段，方案和器件待定。 |

## 新增工程与记录优化

- 新增工程时，在索引里登记用途、工程名、芯片和目录链接。多块板属于同一作品时，可以放在索引的同一行。
- 工程说明里记录用途、开发环境和编译或烧录方法。按需要存放固件源码、原理图与 PCB 源文件、外壳模型，版本记录放在对应工程内。
- 优化项记在对应工程的说明或版本记录里，写清楚现象、期望结果和验证方法。
