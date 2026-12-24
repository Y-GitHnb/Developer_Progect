# 灯板 FLIP · Fluid Box V2.0 Lite

16×16 RGB 灯板重力感应水波与火焰效果。

| 项目资料 | 说明 |
| --- | --- |
| 主控 | ESP32-S3-N16R8 |
| 开发环境 | VS Code + ESP-IDF |
| 当前进度 | 硬件已复刻实现，体验版保留原 FLIP 和 DOOM 算法，新增体感与光效。 |

## 工程入口

- [ESP-IDF 工程](Source_code/firmware/)和[原项目说明](Source_code/README.md)
- [灯板硬件](Source_code/hardware/)与[购置清单](Source_code/docs/购置清单.md)
- 在 ESP-IDF 5.3.2 终端进入 `Source_code/firmware`，执行 `idf.py build`。新工程默认目标为 `esp32s3`。如果已有其他芯片的本地配置，先备份自定义配置，再执行 `idf.py set-target esp32s3`。
- 使用 16 MB Quad Flash 和 8 MB Octal PSRAM（均为 80 MHz），分区见 [partitions-16MiB.csv](Source_code/firmware/partitions-16MiB.csv)。若旧固件分区不同，烧录前请备份需要保留的数据。
- 灯板 DIN 接 GPIO10，MPU6050 的 SCL 接 GPIO4、SDA 接 GPIO5。运行时使用 BOOT（GPIO0）操作。

## Fluid Box V2.0 Lite 体验指南

适配现有 16×16 蛇形灯板。保持 MPU6050 与灯板相对固定，沿用原安装朝向。首次开机默认海洋、亮度第 3 档。若要自动校正小偏差，启动时将灯板水平平放并静止约 1 秒。竖放或晃动会跳过校准。校准只对本次启动有效。

| 操作 | 结果 |
| --- | --- |
| 短按 BOOT | 约 300 ms 后换配色，每个模式有 3 套 |
| 双击 BOOT | 间隔小于 300 ms，亮度在 5、9、14、20 四档循环，每通道最大 20/255 |
| 长按 BOOT 1 秒 | 下一个模式，切换后回到该模式的默认配色 |
| 轻敲两次固定好的外壳 | 间隔约 130～420 ms，切换模式，实验功能。裸板优先用 BOOT |
| 倾斜、快速翻转、摇晃 | 观察水深、碰壁泡沫和飞溅，沿重力反方向冒泡 |
| 静置 30 秒 / 120 秒 | 降亮度 / 熄灯暂停渲染。移动或按键恢复，传感器持续工作，未进入深睡眠 |

模式顺序为 **海洋 → 星空 → 熔岩 → 蜂蜜 → 荧光液 → 汽水 → 流沙 → 原版水流 → 火焰**。设置停止变化 3 秒后写入 NVS。熔岩和蜂蜜通过步长及 FLIP/PIC 混合比例模拟不同手感，泡沫、水滴和气泡属于视觉特效。流沙使用独立的颗粒网格。亮度档位限制单通道输出，不能代替电源电流保护。

### 编译与烧录

在 ESP-IDF 5.3.2 终端进入 `Source_code/firmware`。先检查原项目 [供电注意事项](Source_code/README.md)，避免外接电源和电脑 USB 同时供电。备份旧固件及需要保留的数据。将 COM5 替换为实际串口。

```powershell
idf.py build
idf.py -p COM5 flash
```

测试时先竖起灯板左右倾斜，确认低侧积水。若方向不对，检查模块安装方向和 `GRAVITY/gravity.c` 的轴映射。再测试短按、双击、长按及重启记忆。摇晃误触切换时可调高 `SIM/control.c` 的冲击阈值。目标约 30 FPS，需实机确认。原作者的 firmware/README.md 描述的是旧版任务和接口。

### 主机回归测试

在 firmware 目录下执行（GCC，需先有 build 目录）。

```powershell
gcc -std=c11 -Wall -Wextra -Werror -O2 -Icomponents/BSP/RGB -Icomponents/Middlewares/SIM tests/lite.c components/Middlewares/SIM/control.c components/Middlewares/SIM/effects.c -lm -o build/lite-test.exe
./build/lite-test.exe
```

## 来源

原项目由 ccbaw123 发布。[嘉立创开源项目](https://oshwhub.com/ccbaw123/deng-ban-flip)
