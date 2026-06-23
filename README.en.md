# ESP32-2432S028 Virtual Pet

English | [中文](README.md)

<p align="center">
  <img src="https://img.shields.io/badge/PlatformIO-ESPIDF%2FArduino-ff6600?style=flat&logo=platformio&logoColor=white" alt="PlatformIO">
  <img src="https://img.shields.io/badge/Hardware-ESP32--2432S028-C41E3A?style=flat" alt="ESP32-2432S028">
  <img src="https://img.shields.io/badge/Python-3.8%2B-3776AB?style=flat&logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/Communication-USB%20Serial%20(UART)-0078D6?style=flat" alt="USB Serial">
</p>

A simple animated virtual pet for the ESP32-2432S028 (CYD) board, based on [`esp32-2432s028-list-display`](https://github.com/wx528/esp32-2432s028-list-display).

This project tests the animation capabilities of the ESP32-2432S028.

## Hardware

- Board: ESP32-2432S028 (Cheap Yellow Display)
- Display: ILI9341, 240×320, SPI
- USB-to-UART: CH340 (shows as COM5)

## Pet Behavior

- Moves around the screen and bounces off edges
- Blinks randomly
- Reacts to serial commands: jump, feed, sleep, wake, change color, adjust speed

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

## Interact with the Pet

```bash
# Make the pet jump
.venv\Scripts\python.exe scripts\pet_ctl.py JUMP

# Feed the pet
.venv\Scripts\python.exe scripts\pet_ctl.py FEED

# Put the pet to sleep
.venv\Scripts\python.exe scripts\pet_ctl.py SLEEP

# Wake the pet up
.venv\Scripts\python.exe scripts\pet_ctl.py WAKE

# Change pet color (16-bit RGB565 hex)
.venv\Scripts\python.exe scripts\pet_ctl.py COLOR:F81F

# Adjust movement speed (1~10)
.venv\Scripts\python.exe scripts\pet_ctl.py SPEED:3
```

## Serial Commands

| Command | Description | Example |
|---------|-------------|---------|
| `JUMP` | Pet jumps | `JUMP` |
| `FEED` | Spawn food; pet swims over and eats it | `FEED` |
| `SLEEP` | Pet sleeps with Zzz floating up | `SLEEP` |
| `WAKE` | Wake pet up | `WAKE` |
| `COLOR:<hex>` | Change pet color (RGB565) | `COLOR:F81F` |
| `SPEED:<n>` | Adjust movement speed (1~10) | `SPEED:3` |

ESP32 returns `OK:<CMD>` on success and `ERR:...` on failure.

## Animation Performance

- Pet movement, jumping, and blinking are smooth
- Frame rate is about 30 FPS (`delay(30)` in `loop()`)
- Uses partial redrawing (only clears the pet's old area) instead of full-screen refresh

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

- Previous stage (10-line message display): [`esp32-2432s028-list-display`](https://github.com/wx528/esp32-2432s028-list-display)
- Wired message display: [`esp32-2432s028-wired-message`](https://github.com/wx528/esp32-2432s028-wired-message)
- Original scrolling text demo: [`esp32-2432s028-scrolling-text`](https://github.com/wx528/esp32-2432s028-scrolling-text)
