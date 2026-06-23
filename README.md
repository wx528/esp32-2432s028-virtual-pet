# ESP32-2432S028 有线消息显示

基于 PlatformIO + Arduino 框架的 ESP32-2432S028（CYD）项目。

在原滚动文字示例基础上，增加 **USB 串口（UART）接收 PC 端 Python 脚本发送的消息** 并实时显示的功能。为后续“在 ESP32 上显示并更新列表”做准备。

## 硬件

- 开发板：ESP32-2432S028（Cheap Yellow Display）
- 显示屏：ILI9341，240×320，SPI
- USB 转串口：CH340（识别为 COM5）

## 连接确认

在设备管理器中应看到：

```
USB-SERIAL CH340 (COM5)
```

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

```bash
# 使用项目内 venv 中的 PlatformIO
.\.venv\Scripts\pio.exe run --target upload
```

## 串口监视

```bash
.\.venv\Scripts\pio.exe device monitor
```

## 从 PC 发送消息

烧录完成后，ESP32 会通过同一根 USB 线监听串口命令。运行：

```bash
python scripts/send_message.py "Hello ESP32"
```

或显式使用命令前缀：

```bash
python scripts/send_message.py "TEXT:Hello ESP32"
python scripts/send_message.py "SPEED:5"
python scripts/send_message.py "CLEAR"
```

可用参数：

```bash
python scripts/send_message.py --port COM5 --baud 115200 "TEXT:Hello World"
```

## 串口通信协议

命令以换行符 `\n` 结尾，格式为 `CMD:VALUE`（`VALUE` 可空）：

| 命令 | 说明 | 示例 |
|------|------|------|
| `TEXT` | 更新滚动文字 | `TEXT:Hello World` |
| `SPEED` | 更新滚动速度（1~50） | `SPEED:5` |
| `CLEAR` | 清空滚动文字 | `CLEAR` |
| `LIST` | （预留）后续用于列表更新 | `LIST:item1\|item2\|item3` |

如果发送的内容没有 `:`，则默认当作 `TEXT` 处理。

ESP32 收到有效命令后会返回 `OK:...`，错误时返回 `ERR:...`。

## 自定义

- 修改默认滚动内容：编辑 `src/main.cpp` 中的 `scrollText`
- 修改默认速度：调整 `speed` 变量
- 修改颜色：调整 `textColor` / `bgColor`
- 中文显示：需要额外加载中文字库，默认仅支持 ASCII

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
