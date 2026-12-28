# 桌面小电视 V4 大屏 · 4.2.0

适用于 ESP32-S3、16 MB Flash、OPI PSRAM 和 ST7789 横屏（320 × 240）。本版默认关闭应用串口日志和性能采样。固件、源码和备份均含私人配置或照片，请仅在本地保管。

## 开机与配网

1. 上电后转动旋钮选桌面，按下确认。6 秒内不操作会沿用上次的选择，转动后会等待确认。模式 1～5 依次为竹影听风、荷塘游鱼、月下鲸跃、星际漫游、听雨小熊。
2. 首次使用或选择模式 6 时，手机连接开放热点 **桌面小电视**。若未自动弹出网页，打开 [配网页](http://192.168.4.1)。填写 2.4 GHz Wi-Fi 名称和密码。城市留空按公网 IP 定位，也可以从[城市表](docs/cityCode.js)查找区县，填写 9 位 `AREAID`。
3. 保存后设备重启。已配网的设备掉线时约每 30 秒重连一次。更换路由器或修改城市时按 SW2 复位，再选模式 6。
4. 两台设备使用相同版本和配对配置。第一台保留 A，第二台在「设备配对」中选择 B 并保存。联网校时后连接 MQTT。灰点表示尚未完成订阅，橙点表示等待另一台，绿点表示对方在线。心跳间隔 25 秒，75 秒无消息会撤销在线标记。

## 旋钮操作

旋转切页，单击进入或确认，编辑时长按 1.2 秒取消。普通浏览时长按直达心意卡片，双击快速发送想念，收到卡片后单击已读。消息没有离线信箱，每次保留一条未读卡片。

| 页面 | 用法 |
| --- | --- |
| 天气时钟、纪念日 | 单击互相切换。纪念日起点在 [loveConfig.h](config/loveConfig.h) 设置 |
| 倒计时 | 以 15 分钟为单位调整下班时间，按设备身份保存形象。默认 A 男、B 女 |
| 叮当的家 | 单击选喂食、摸头、陪玩或串门。陪玩时旋转移动逗猫棒，停稳约 0.35 秒再按下。串门需要两端在线并收到应答 |
| 心意卡片、互动灯光 | 旋转选择卡片或预览颜色，按下发送 |
| 游戏大厅 | 双机可划拳、掷骰子。单机可玩打砖块和星际战机。旋转移动，打砖块先单击发球，游戏中单击暂停或恢复，结束后单击重开，长按退出 |
| 屏幕亮度 | 自动调光或手动 20%～100%，旋转预览，单击保存 |

工作日 08:30 起人物在书桌前工作，各自到下班时间后躺床看手机，默认 17:30 下班。周末和内置节日当天休息，未覆盖完整连休和调休补班。夜间 22:00 至次日 07:00 优先显示睡觉，闲置 60 秒后回到低亮夜钟。

## 构建与排查

用 VS Code 的 PlatformIO 打开本目录，选择 `esp32-s3-devkitm-1`，点击 Build 或运行 `pio run`。环境、库版本和分区见 [platformio.ini](platformio.ini)。构建自动打包现有资源，无需重新生成原画。应用镜像为 `.pio/build/esp32-s3-devkitm-1/firmware.bin`。

烧录时通过 USB 选择正确端口并使用 PlatformIO Upload。从旧分区升级时需一并写入匹配的引导和 `default_16MB.csv` 分区表。单独的应用镜像不能当作整片 Flash 镜像使用。

- [device.h](config/device.h) 管理板级选项、作息和动效。`TV_DIAGNOSTICS` 默认为 `0`，需要排查时改成 `1` 后重新编译，串口波特率为 115200，可配合 [board_capture.py](tools/board_capture.py) 采集。排查后恢复为 `0` 并重新构建。芯片启动信息和底层异常仍可能输出。
- `config/mqttSecrets.h` 存放连接凭据，[emqxsl-ca.crt](src/Love/emqxsl-ca.crt) 为服务端校验证书。分享代码前需移除私人配置、照片以及包含这些内容的二进制文件。
- 屏幕使用 40 MHz 同步 SPI、旋转值 3 和 24 行内部 SRAM 缓冲。MISO 未接，保持 `startWrite / pushImage / endWrite` 路径，避免此前首帧 DMA 等待卡死的问题。

| 外设 | GPIO |
| --- | --- |
| LCD MOSI / SCLK / CS / DC / RST | 8 / 9 / 10 / 11 / 7 |
| 旋钮 A / B / 按压 | 13 / 21 / 14，按压低有效 |
| 背光 / WS2812 / 蜂鸣器 | 12 / 6 / 1 |
| BH1750、SHT40 共用 I²C | SDA 4，SCL 5，100 kHz |

## 资源与回归测试

只在修改相应素材时重新生成。请从工程根目录执行。

| 内容 | 命令 |
| --- | --- |
| 时钟和太空人 | Windows 上的 PowerShell 7 下运行 `pwsh -File img/pack.ps1` |
| 雨天动画 | 安装 Node.js 和 sharp，运行 `node img/packRain.js` |
| 开机图、场景、图标和字库 | 在安装对应字体的 Windows 上运行 `powershell.exe -NoProfile -File img/atelier/pack.ps1`，字表见 [glyphs.txt](img/atelier/glyphs.txt) |
| 卧床人物 | `node tools/bed_atlas.js` 更新小屋图集，加 `--check` 仅校验 |

先完成一次 `pio run`，再用安装了 pyserial 的 Python（可用 PlatformIO 自带环境）、gcc、g++、ar 和装有 sharp 的 Node.js 运行本机检查。生成的预览位于 `.pio/previews`，构建目录无需纳入源码。

```powershell
Get-ChildItem test -Filter '*_test.cpp' | ForEach-Object {
    $exe = ".pio/$($_.BaseName).exe"
    g++ -std=c++11 -Wall -Wextra -Werror $_.FullName -o $exe
    if ($LASTEXITCODE) { throw $_.Name }
    & $exe
    if ($LASTEXITCODE) { throw $_.Name }
}
python -B test/board_log_test.py
python -B test/packed_assets_test.py
node tools/bed_atlas.js --check
python -B test/lvgl_sim/run.py --kitten --preview --motion
```
