# ESP32-2432S028 虚拟宠物

[English](README.en.md) | 中文

<p align="center">
  <img src="https://img.shields.io/badge/PlatformIO-ESPIDF%2FArduino-ff6600?style=flat&logo=platformio&logoColor=white" alt="PlatformIO">
  <img src="https://img.shields.io/badge/Hardware-ESP32--2432S028-C41E3A?style=flat" alt="ESP32-2432S028">
  <img src="https://img.shields.io/badge/Python-3.8%2B-3776AB?style=flat&logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/Communication-USB%20Serial%20(UART)-0078D6?style=flat" alt="USB Serial">
</p>

基于 `esp32-2432s028-list-display` 改造的 ESP32-2432S028（CYD）项目。

一个会动的简单虚拟宠物，用来测试 ESP32-2432S028 的动画性能。

## 硬件

- 开发板：ESP32-2432S028（Cheap Yellow Display）
- 显示屏：ILI9341，240×320，SPI
- USB 转串口：CH340（识别为 COM5）

## 宠物行为

- 在屏幕上自由移动，碰到边界会反弹
- 随机眨眼
- 可以通过串口命令互动：跳跃、喂食、睡觉、唤醒、换颜色、调速

## 依赖

### ESP32 端

项目使用 PlatformIO，依赖已在 `platformio.ini` 中声明：

- `bodmer/TFT_eSPI @ ^2.5.43`

### PC 端

```bash
pip install -r requirements.txt
```

或只安装 `pyserial`：

```bash
pip install pyserial
```

## 编译烧录

> **注意**：这块板子需要手动进入下载模式，详见 `AGENTS.md` 中的实操经验。

```bash
.\.venv\Scripts\pio.exe run --target upload
```

## 与宠物互动

```bash
# 让宠物跳一下
.venv\Scripts\python.exe scripts\pet_ctl.py JUMP

# 喂食
.venv\Scripts\python.exe scripts\pet_ctl.py FEED

# 睡觉
.venv\Scripts\python.exe scripts\pet_ctl.py SLEEP

# 唤醒
.venv\Scripts\python.exe scripts\pet_ctl.py WAKE

# 换颜色（16 位 RGB565 十六进制）
.venv\Scripts\python.exe scripts\pet_ctl.py COLOR:F81F

# 调整移动速度（1~10）
.venv\Scripts\python.exe scripts\pet_ctl.py SPEED:3
```

## 串口命令

| 命令 | 说明 | 示例 |
|------|------|------|
| `JUMP` | 宠物跳跃 | `JUMP` |
| `FEED` | 在随机位置出现食物，宠物会游过去吃掉 | `FEED` |
| `SLEEP` | 宠物睡觉，头顶冒 Zzz | `SLEEP` |
| `WAKE` | 唤醒宠物 | `WAKE` |
| `COLOR:<hex>` | 改变宠物颜色（RGB565） | `COLOR:F81F` |
| `SPEED:<n>` | 调整移动速度（1~10） | `SPEED:3` |

ESP32 返回 `OK:<CMD>` 表示执行成功，`ERR:...` 表示失败。

## 动画性能观察

- 宠物移动、跳跃、眨眼：流畅
- 帧率约 30 FPS（`loop()` 中 `delay(30)`）
- 使用局部重绘（只擦除宠物旧位置区域），而非全屏刷新

## 引脚定义

在 `platformio.ini` 中通过 `build_flags` 配置：

| 功能 | GPIO |
|------|------|
| TFT_MISO | 12 |
| TFT_MOSI | 13 |
| TFT_SCLK | 14 |
| TFT_CS   | 15 |
| TFT_DC   | 2  |
| TFT_RST  | 4  |
| TFT_BL   | 21 |

## 相关仓库

- 前一阶段（十行消息显示）：https://github.com/wx528/esp32-2432s028-list-display
- 有线消息显示：https://github.com/wx528/esp32-2432s028-wired-message
- 最初滚动文字示例：https://github.com/wx528/esp32-2432s028-scrolling-text
