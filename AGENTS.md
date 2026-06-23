# Agent Notes

本项目位于 `E:\Projects\00test\esp32-2432s028-virtual-pet`，是基于 `esp32-2432s028-list-display` 改造的虚拟宠物动画项目。

## 烧录特别注意（实操经验）

这块 ESP32-2432S028（Cheap Yellow Display / CYD）板载 CH340 USB 转串口，**自动下载电路在这块板子上不起作用**。经过多次实操，确认以下流程最可靠。

### 标准烧录流程

1. **先按住 BOOT 按钮，不要松开**
2. 运行 PlatformIO 上传命令：
   ```powershell
   .\.venv\Scripts\pio.exe run --target upload
   ```
3. 观察命令输出，当出现 `Serial port COM5` 并开始打印 `Connecting.....` 时，**松开 BOOT 按钮**
4. 等待上传完成，出现 `========================= [SUCCESS] ...`
5. **上传成功后，按一下 RST（EN）按钮**，让 ESP32 从正常启动模式运行程序
6. 此时屏幕会显示虚拟宠物，ESP32 会通过串口打印 `ESP32-2432S028 Virtual Pet Ready`

> **关键经验**：如果只松 BOOT 不按 RST，ESP32 可能还停留在下载模式相关状态，后续 Python 串口通信会收不到 `OK:` 响应。所以**第五步按 RST 是必须的**。

### 常见错误

#### 1. 上传时提示 Wrong boot mode

```
A fatal error occurred: Failed to connect to ESP32: Wrong boot mode detected (0x13)!
The chip needs to be in download mode.
```

原因：BOOT 没按住，或者松得太早。

解决办法：重新按住 BOOT，再跑一次上传命令，直到出现 `Connecting.....` 再松。

#### 2. 上传成功但 Python 发命令没反应

原因：上传完成后没有按 RST，ESP32 没有进入正常程序运行模式。

解决办法：按一下 RST 按钮，等屏幕显示宠物后再用 Python 发命令。

#### 3. Python 第一次发命令返回启动信息

例如返回 `ESP32-2432S028 Virtual Pet Ready` 而不是 `OK:JUMP`。

原因：Python 打开串口时触发了 ESP32 复位。Python 脚本已内置自动重试机制，通常第二次会成功返回 `OK:`。

## 串口通信

- 波特率：115200
- 端口：COM5（在 `platformio.ini` 中配置）
- Python 脚本：`scripts/pet_ctl.py`
- 依赖：`pyserial`（已安装在项目 `.venv` 中）

### 命令

| 命令 | 说明 |
|------|------|
| `JUMP` | 宠物跳跃 |
| `FEED` | 出现食物，宠物游过去吃掉 |
| `SLEEP` | 宠物睡觉，头顶冒 Zzz |
| `WAKE` | 唤醒宠物 |
| `COLOR:<hex>` | 改变颜色（RGB565 十六进制） |
| `SPEED:<n>` | 调整速度（1~10） |

ESP32 返回 `OK:<CMD>` 或 `ERR:...`。Python 脚本成功时退出码为 `0`，失败时为 `1`。

## 动画实现要点

- 使用 `TFT_eSPI` 直接绘制圆形、椭圆等图形
- 采用**局部重绘**：只擦除宠物旧位置附近区域，不是全屏清屏
- `loop()` 中 `delay(30)`，目标约 30 FPS
- 宠物状态机：`STATE_NORMAL`、`STATE_SLEEPING`、`STATE_EATING`、`STATE_JUMPING`

## 相关仓库

- 前一阶段（十行消息显示）：https://github.com/wx528/esp32-2432s028-list-display
- 有线消息显示：https://github.com/wx528/esp32-2432s028-wired-message
- 最初滚动文字示例：https://github.com/wx528/esp32-2432s028-scrolling-text
