#!/usr/bin/env python3
"""
通过 USB 串口向 ESP32 的指定行发送消息。

用法示例：
    python scripts/send_message.py 1 "TEXT:god damn it"
    python scripts/send_message.py 3 "Hello line 3"
    python scripts/send_message.py 5 CLEAR
    python scripts/send_message.py --all CLEAR

协议：
    TEXT:<line>:<content>   在第 line 行显示文字（line 为 1~10）
    CLEAR:<line>            清空第 line 行
    CLEAR                   清空所有行
"""

import argparse
import sys
import time

import serial


def send_raw(port: str, baudrate: int, command: str, timeout: float = 2.0) -> str:
    """向 ESP32 发送一条原始命令并返回响应。"""
    with serial.Serial(port, baudrate, timeout=timeout) as ser:
        time.sleep(0.1)
        ser.reset_input_buffer()
        line = (command + "\n").encode("utf-8")
        ser.write(line)
        ser.flush()
        response = ser.readline().decode("utf-8", errors="ignore").strip()
        return response


def build_command(line: int | None, message: str) -> str:
    """根据行号和用户输入构造串口命令。"""
    message = message.strip()

    # 如果用户输入的是 CLEAR，且指定了行号，则构造 CLEAR:<line>
    if message.upper() == "CLEAR" and line is not None:
        return f"CLEAR:{line}"

    # 如果用户输入的是 CLEAR，且没指定行号（--all），则发送 CLEAR
    if message.upper() == "CLEAR" and line is None:
        return "CLEAR"

    # 如果用户输入已包含 TEXT: 前缀，去掉它（因为我们要自己加行号）
    prefix = "TEXT:"
    if message.upper().startswith(prefix):
        content = message[len(prefix):]
    else:
        content = message

    if line is None:
        raise ValueError("必须指定行号，或使用 --all 发送 CLEAR")

    return f"TEXT:{line}:{content}"


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Send a message to a specific line on ESP32 via USB Serial."
    )
    parser.add_argument(
        "line",
        nargs="?",
        type=int,
        help="Line number (1~10) to update",
    )
    parser.add_argument(
        "message",
        help="Message or command to send",
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help="Send CLEAR to all lines (only valid with CLEAR command)",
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
    args = parser.parse_args()

    if args.all:
        line = None
        if args.line is not None:
            print("--all 与 line 不能同时指定", file=sys.stderr)
            return 1
    else:
        if args.line is None:
            print("必须指定行号（1~10）", file=sys.stderr)
            return 1
        if not 1 <= args.line <= 10:
            print("行号必须在 1~10 之间", file=sys.stderr)
            return 1
        line = args.line

    try:
        command = build_command(line, args.message)
        response = send_raw(args.port, args.baud, command, args.timeout)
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
