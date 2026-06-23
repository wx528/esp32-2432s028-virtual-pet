#!/usr/bin/env python3
"""
控制 ESP32 上的虚拟宠物。

用法示例：
    python scripts/pet_ctl.py JUMP
    python scripts/pet_ctl.py FEED
    python scripts/pet_ctl.py SLEEP
    python scripts/pet_ctl.py WAKE
    python scripts/pet_ctl.py COLOR:F81F
    python scripts/pet_ctl.py SPEED:3
"""

import argparse
import sys
import time

import serial


def read_response(ser: serial.Serial, timeout: float) -> str | None:
    deadline = time.time() + timeout
    while time.time() < deadline:
        if ser.in_waiting > 0:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if line:
                return line
        time.sleep(0.01)
    return None


def send_command(port: str, baudrate: int, command: str, timeout: float = 2.0) -> tuple[str, bool]:
    with serial.Serial(port, baudrate, timeout=timeout) as ser:
        time.sleep(0.3)
        ser.reset_input_buffer()

        for attempt in range(2):
            ser.write((command + "\n").encode("utf-8"))
            ser.flush()

            response = read_response(ser, timeout)
            if response:
                if response.startswith("OK:"):
                    return response, True
                if response.startswith("ERR:"):
                    return response, False
                if "Ready" in response and attempt == 0:
                    time.sleep(0.3)
                    ser.reset_input_buffer()
                    continue
                return response, False

            if attempt == 0:
                time.sleep(0.3)
                ser.reset_input_buffer()

        return "(no response)", False


def main() -> int:
    parser = argparse.ArgumentParser(description="Control the ESP32 virtual pet via USB Serial.")
    parser.add_argument(
        "command",
        help="Command to send (JUMP, FEED, SLEEP, WAKE, COLOR:<hex>, SPEED:<1~10>)",
    )
    parser.add_argument(
        "--port",
        default="COM5",
        help="Serial port (default: COM5)",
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
        help="Serial read timeout (default: 2.0)",
    )
    args = parser.parse_args()

    try:
        response, is_ok = send_command(args.port, args.baud, args.command, args.timeout)
        print(response)
        return 0 if is_ok else 1
    except serial.SerialException as exc:
        print(f"Serial error: {exc}", file=sys.stderr)
        return 1
    except Exception as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
