#!/usr/bin/env python3
"""
通过 USB 串口向 ESP32 发送消息。

用法示例：
    python scripts/send_message.py "Hello ESP32"
    python scripts/send_message.py "TEXT:Hello ESP32"
    python scripts/send_message.py --port COM5 --baud 115200 "SPEED:5"
    python scripts/send_message.py "CLEAR"

协议：
    TEXT:<content>   更新滚动文字
    SPEED:<1~50>     更新滚动速度
    CLEAR            清空滚动文字
    LIST:<item|...>  （预留）后续用于列表更新
"""

import argparse
import sys
import time

import serial


def send_command(port: str, baudrate: int, command: str, timeout: float = 2.0) -> str:
    """向 ESP32 发送一条命令并返回响应。"""
    with serial.Serial(port, baudrate, timeout=timeout) as ser:
        # 等待一小会儿，让串口稳定
        time.sleep(0.1)
        # 清空接收缓冲区
        ser.reset_input_buffer()
        # 发送命令（以换行符结尾）
        line = (command + "\n").encode("utf-8")
        ser.write(line)
        ser.flush()
        # 读取响应
        response = ser.readline().decode("utf-8", errors="ignore").strip()
        return response


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Send a message/command to ESP32 via USB Serial (UART)."
    )
    parser.add_argument(
        "--port",
        default="COM5",
        help="Serial port connected to ESP32 (default: COM5)",
    )
    parser.add_argument(
        "--baud",
        type=int,
        default=115200,
        help="Baud rate (default: 115200)",
    )
    parser.add_argument(
        "--timeout",
        type=float,
        default=2.0,
        help="Serial read timeout in seconds (default: 2.0)",
    )
    parser.add_argument(
        "message",
        help="Message or command to send",
    )
    args = parser.parse_args()

    try:
        response = send_command(args.port, args.baud, args.message, args.timeout)
        print(response if response else "(no response)")
        return 0
    except serial.SerialException as exc:
        print(f"Serial error: {exc}", file=sys.stderr)
        return 1
    except Exception as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
