# 灯板 FLIP

16×16 RGB 灯板重力感应水波与火焰效果。

| 项目资料 | 说明 |
| --- | --- |
| 主控 | ESP32-S3 |
| 开发环境 | VS Code + ESP-IDF |
| 当前进度 | 硬件已复刻实现，固件沿用原作者程序。 |

## 工程入口

- [ESP-IDF 工程](Source_code/firmware/)和[原项目说明](Source_code/README.md)
- [灯板硬件](Source_code/hardware/)与[购置清单](Source_code/docs/购置清单.md)
- 购置清单的板卡为 ESP32-S3-N16R8。随附的 [dependencies.lock](Source_code/firmware/dependencies.lock) 记录 `target: esp32`，实际复现时使用的 ESP-IDF 构建目标待补录。

## 来源

原项目由 ccbaw123 发布。[嘉立创开源项目](https://oshwhub.com/ccbaw123/deng-ban-flip)
