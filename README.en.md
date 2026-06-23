# ESP32-2432S028 10-Line Message Display

English | [中文](README.md)

<p align="center">
  <img src="https://img.shields.io/badge/PlatformIO-ESPIDF%2FArduino-ff6600?style=flat&logo=platformio&logoColor=white" alt="PlatformIO">
  <img src="https://img.shields.io/badge/Hardware-ESP32--2432S028-C41E3A?style=flat" alt="ESP32-2432S028">
  <img src="https://img.shields.io/badge/Python-3.8%2B-3776AB?style=flat&logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/Communication-USB%20Serial%20(UART)-0078D6?style=flat" alt="USB Serial">
</p>

A 10-line message display project for the ESP32-2432S028 (CYD) board, based on [`esp32-2432s028-wired-message`](https://github.com/wx528/esp32-2432s028-wired-message).

Each line can be updated independently from a PC via USB Serial (UART).

## Hardware

- Board: ESP32-2432S028 (Cheap Yellow Display)
- Display: ILI9341, 240×320, SPI
- USB-to-UART: CH340 (shows as COM5)

## Dependencies

### ESP32 side

This project uses PlatformIO. Dependencies are declared in `platformio.ini`:

- `bodmer/TFT_eSPI @ ^2.5.43`

### PC side

```bash
pip install -r requirements.txt
```

Or install `pyserial` directly:

```bash
pip install pyserial
```

## Build & Upload

> **Important**: This board requires a manual download-mode sequence. See `AGENTS.md` for the practical procedure.

```bash
.\.venv\Scripts\pio.exe run --target upload
```

## Update a Line from PC

```bash
# Display text on line 1
.venv\Scripts\python.exe scripts\send_message.py 1 "TEXT:god damn it"

# Short form without TEXT: prefix
.venv\Scripts\python.exe scripts\send_message.py 1 "god damn it"

# Update line 3
.venv\Scripts\python.exe scripts\send_message.py 3 "Hello line 3"

# Clear line 5
.venv\Scripts\python.exe scripts\send_message.py 5 CLEAR

# Clear all lines
.venv\Scripts\python.exe scripts\send_message.py --all CLEAR
```

## Serial Protocol

Commands end with `\n`:

| Command | Description | Example |
|---------|-------------|---------|
| `TEXT:<line>:<content>` | Show content on line | `TEXT:1:hello` |
| `CLEAR:<line>` | Clear line | `CLEAR:5` |
| `CLEAR` | Clear all lines | `CLEAR` |

`<line>` must be between 1 and 10.

ESP32 returns explicit status:

| Response | Meaning |
|----------|---------|
| `OK:TEXT:<line>` | Line updated successfully |
| `OK:CLEAR:<line>` | Line cleared successfully |
| `OK:CLEAR_ALL` | All lines cleared |
| `ERR:LINE_RANGE:<line>` | Line number out of range |
| `ERR:UNKNOWN_CMD:<cmd>` | Unknown command |
| `ERR:MISSING_VALUE:<cmd>` | Missing command parameter |
| `ERR:BAD_FORMAT` | Bad command format |
| `ERR:TOO_LONG` | Command too long |

The Python script returns exit code `0` on success and `1` on failure.

## Display Layout

- Title `ESP32-2432S028` at the top
- 10 lines below, line numbers 1~10 on the left, content on the right
- Each line is 28 pixels high, font size 2 (~16px)

## Customization

- Default content: edit the `lines` array initialization in `src/main.cpp`
- Number of lines: adjust `MAX_LINES`, `lineHeight`, `lineStartY`
- Colors: adjust `bgColor`, `titleColor`, `textColor`, `lineNumColor`
- Chinese characters: require an additional font library; ASCII only by default

## Pinout

Configured via `build_flags` in `platformio.ini`:

| Function | GPIO |
|----------|------|
| TFT_MISO | 12 |
| TFT_MOSI | 13 |
| TFT_SCLK | 14 |
| TFT_CS   | 15 |
| TFT_DC   | 2  |
| TFT_RST  | 4  |
| TFT_BL   | 21 |

## Related Repos

- Previous stage (single scrolling message): [`esp32-2432s028-wired-message`](https://github.com/wx528/esp32-2432s028-wired-message)
- Original scrolling text demo: [`esp32-2432s028-scrolling-text`](https://github.com/wx528/esp32-2432s028-scrolling-text)
