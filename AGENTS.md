# Agent Notes

本项目位于 `E:\Projects\00test\esp32-2432s028-wired-message`，是基于 `esp32-2432s028-scrolling-text` 改造的有线消息显示项目。

## 烧录特别注意

这块 ESP32-2432S028（Cheap Yellow Display / CYD）板载 CH340 USB 转串口，**自动下载电路在这块板子上不起作用**。

### 正确烧录步骤

1. **先按住 BOOT 按钮不要松开**
2. 运行 PlatformIO 上传命令：
   ```powershell
   C:\Users\muchj\Developer\esp32-2432s028-scrolling-text\.venv\Scripts\pio.exe run --target upload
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

### 传统方法为什么不行

很多教程说的“按住 BOOT → 按一下 RST → 松开 BOOT”在这块板子上**不能可靠进入下载模式**。实际验证有效的办法是：**上传命令运行期间一直按住 BOOT，看到 `Connecting.....` 后再松开**。

## 串口通信

- 波特率：115200
- 端口：COM5（在 `platformio.ini` 中配置）
- Python 脚本：`scripts/send_message.py`
- 依赖：`pyserial`（已安装在项目 `.venv` 中）

### 协议

命令以 `\n` 结尾，格式 `CMD:VALUE`：

| 命令 | 说明 | 示例 |
|------|------|------|
| `TEXT` | 更新滚动文字 | `TEXT:Hello World` |
| `SPEED` | 更新滚动速度（1~50） | `SPEED:5` |
| `CLEAR` | 清空滚动文字 | `CLEAR` |
| `LIST` | （预留）后续用于列表更新 | `LIST:item1\|item2\|item3` |

不带 `:` 的消息默认当作 `TEXT` 处理。

### 使用示例

```powershell
cd E:\Projects\00test\esp32-2432s028-wired-message
.venv\Scripts\python.exe scripts\send_message.py "TEXT:Hello from Python"
```

## 已知现象

Python 脚本第一次打开串口时，可能会触发 ESP32 复位，返回启动信息 `ESP32-2432S028 Wired Message Ready`。第二次发送命令即可正常返回 `OK:...`。如果后续要消除这个现象，可在打开串口后增加等待时间，或连发两条命令。

## 相关仓库

- 原项目：https://github.com/wx528/esp32-2432s028-scrolling-text
- 本项目：https://github.com/wx528/esp32-2432s028-wired-message
