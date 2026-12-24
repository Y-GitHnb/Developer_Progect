# Fluid Box 24 × 24  |  灯板_ai_V2

嘉立创 EDA 专业版工程为 FLIP流体 → 灯板_ai_V2 → 灯板_ai_V2_sch。仅修改原理图，V1 和 PCB 保留原状。

## 分区与固件

| 图页 | 功能 |
| --- | --- |
| 01_Core | ESP32-S3-WROOM-1-N16R8，双 I²C、按键、复位、电量采样 |
| 02_Power | USB-C 下载、ESD、BQ24074 电源路径与充电、TPS63020 升降压 |
| 03_Sensors | LSM6DS3TR-C、ICS-43434、BH1750、四边霍尔、蜂鸣器与振动接口 |
| LED_A1～A3 / B1～B3 | 左、右半屏各三个 12 × 8 区。每区一颗 IS31FL3741A |

坐标从左上角 (0,0) 开始，位号 LED(1 + 24y + x)。左侧 GPIO4 SCL、GPIO5 SDA，右侧 GPIO6 SCL、GPIO7 SDA。两侧从上到下均为 7 位地址 0x30、0x31、0x32（写地址字节 0x60、0x62、0x64）。每区局部行 r 对应 SW(r+1)，局部列 n 对应 CS(3n+1) 红、CS(3n+2) 蓝、CS(3n+3) 绿。共阳脚 2，阴极 1/3/4 分别是 R/B/G。CS37～39、SW9 和 INTB 不接。GPIO15 为 LED_EN，初始由下拉保持关闭。点亮时从低全局电流和低占空比开始。先测单点三色、逐行、逐列，再验证满屏压降、温升和电池续航。

旧版固件的 WS2812 和 MPU6050 驱动需换成矩阵和新 IMU 驱动。姿态中断 GPIO8，麦克风 CLK/WS/SD 为 16/17/18，北东南西霍尔为 9/10/11/12，马达与蜂鸣器为 13/14，A、B 为 21/47，电量为 GPIO1，BOOT 为 GPIO0。I²C A 与传感器共用，速率需服从最慢的器件。

## 打样前复核

- J2 使用带独立保护的单节 4.2 V 锂电池，1 正、2 温度检测、3 地。温度端需匹配 103AT-2 10 kΩ NTC。选电池时核对极性、允许充电电流与放电能力。充电目标约 297 mA，USB 输入按 500 mA 档设计。满屏及射频峰值可能超过 USB 输入能力，应限制显示电流并验证电源路径。
- SW1 控制 3V3 稳压器，VSYS 仍给灯驱供电。需要测试关机漏电、低电量时蓝绿通道压差、温度检测、充电温升和 USB 枚举。勿把关机当作电池物理隔离。
- J3 接外置 3 V ERM 马达，1 正、2 开关负端。电芯、马达、磁铁及光学件不在板载 BOM。磁铁偏置安装，先验证自触发、拼接间距和振动干扰。保留天线净空、麦克风声孔和环境光窗口。
- 2 mm 点距对应约 48 mm 显示区域。LED 推荐焊盘总宽接近 1.9 mm，须先核对相邻焊盘间距、阻焊桥、钢网及板厂能力。50 mm 灯板和 58 mm 整机仅为目标，未验证 PCB 扇出、结构及热设计。
- BOM 库存来自立创国际站商品页查询快照，非锁库存，采购前按料号复查国内仓及贴片可用量。

## 资料

- [LED 产品及手册](https://www.lcsc.com/product-detail/C404281.html)
- [IS31FL3741A](https://www.lumissil.com/assets/pdf/core/IS31FL3741A_DS.pdf)
- [BQ24074](https://www.ti.com/lit/ds/symlink/bq24074.pdf)
- [TPS63020](https://www.ti.com/lit/ds/symlink/tps63020.pdf)
- [LSM6DS3TR-C](https://www.st.com/resource/en/datasheet/lsm6ds3tr-c.pdf)
