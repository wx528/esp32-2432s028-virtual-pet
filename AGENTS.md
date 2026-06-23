# Agent Notes

本项目位于 `E:\Projects\00test\esp32-2432s028-list-display`，是基于 `esp32-2432s028-wired-message` 改造的十行消息显示项目。

## 烧录特别注意

这块 ESP32-2432S028（Cheap Yellow Display / CYD）板载 CH340 USB 转串口，**自动下载电路在这块板子上不起作用**。

### 正确烧录步骤

1. **先按住 BOOT 按钮不要松开**
2. 运行 PlatformIO 上传命令：
   ```powershell
   .\.venv\Scripts\pio.exe run --target upload
   ```
3. 当命令输出出现 `Serial port COM5` 或开始打印 `Connecting.....` 时，**松开 BOOT 按钮**
4. 等待上传完成

### 常见错误

如果看到下面错误，说明 BOOT 按钮没按好或松得太早：

```
A fatal error occurred: Failed to connect to ESP32: Wrong boot mode detected (0x13)!
The chip needs to be in download mode.
```

此时重新按住 BOOT，再跑一次上传命令即可。

## 串口通信

- 波特率：115200
- 端口：COM5（在 `platformio.ini` 中配置）
- Python 脚本：`scripts/send_message.py`
- 依赖：`pyserial`（已安装在项目 `.venv` 中）

### 协议

命令以 `\n` 结尾：

| 命令 | 说明 | 示例 |
|------|------|------|
| `TEXT:<line>:<content>` | 在第 line 行显示内容 | `TEXT:1:hello` |
| `CLEAR:<line>` | 清空第 line 行 | `CLEAR:5` |
| `CLEAR` | 清空所有行 | `CLEAR` |

`<line>` 范围是 1~10。

### Python 脚本用法

```powershell
# 在第 1 行显示文字
.venv\Scripts\python.exe scripts\send_message.py 1 "TEXT:god damn it"

# 简写
.venv\Scripts\python.exe scripts\send_message.py 1 "god damn it"

# 清空第 5 行
.venv\Scripts\python.exe scripts\send_message.py 5 CLEAR

# 清空所有行
.venv\Scripts\python.exe scripts\send_message.py --all CLEAR
```

## 显示布局

- 标题在屏幕顶部
- 下方 10 行，每行高度 28 像素
- 行号显示在左侧（黄色），内容显示在右侧（白色）
- 字体大小 2（约 16px）

## 已知现象

Python 脚本第一次打开串口时，可能会触发 ESP32 复位，返回启动信息 `ESP32-2432S028 List Display Ready`。第二次发送命令即可正常返回 `OK:...`。

## 相关仓库

- 前一阶段（单条滚动消息）：https://github.com/wx528/esp32-2432s028-wired-message
- 最初滚动文字示例：https://github.com/wx528/esp32-2432s028-scrolling-text
