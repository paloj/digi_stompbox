#!/usr/bin/env python3
"""
Generate simulated tap events by repeatedly writing to a GPIO input.
This is useful for automated latency testing without manual tapping.

Requires: PySerial (pip install pyserial)

Usage:
    python automated_tap_test.py --port /dev/ttyUSB0 --taps 10 --interval 500
"""

import argparse
import time
import serial


def send_tap_command(ser, duration_ms=50):
    """Send a command to simulate a tap (GPIO pulse)."""
    # Command format (adjust based on your firmware protocol):
    # 'T<duration_ms>' triggers a simulated tap for the given duration
    command = f"T{duration_ms}\n".encode()
    ser.write(command)
    time.sleep((duration_ms + 10) / 1000.0)  # Wait for tap to complete + overhead


def automated_tap_test(port, num_taps=10, interval_ms=500, log_output=None):
    """Run automated tap test and optionally log output."""
    
    try:
        ser = serial.Serial(port, 115200, timeout=1.0)
    except serial.SerialException as e:
        print(f"Error opening {port}: {e}")
        return
    
    print(f"Connected to {port} at 115200 baud")
    print(f"Running {num_taps} taps with {interval_ms} ms interval...\n")
    
    if log_output:
        log_file = open(log_output, 'w')
    else:
        log_file = None
    
    try:
        for tap_num in range(num_taps):
            print(f"Tap {tap_num + 1}/{num_taps}...", end='', flush=True)
            send_tap_command(ser, duration_ms=20)
            time.sleep(interval_ms / 1000.0)
            
            # Read any output from Pico (latency measurements, etc.)
            while ser.in_waiting:
                line = ser.readline().decode(errors='ignore').strip()
                if line:
                    print(f"\n  {line}")
                    if log_file:
                        log_file.write(line + "\n")
            
            print(" done")
        
        print("\nTest complete.")
    
    finally:
        if log_file:
            log_file.close()
        ser.close()


def main():
    parser = argparse.ArgumentParser(description="Automated tap test")
    parser.add_argument("--port", required=True, help="Serial port (e.g., /dev/ttyUSB0 or COM3)")
    parser.add_argument("--taps", type=int, default=10, help="Number of taps to simulate")
    parser.add_argument("--interval", type=int, default=500, help="Interval between taps (ms)")
    parser.add_argument("--log", help="Optional output log file")
    
    args = parser.parse_args()
    automated_tap_test(args.port, num_taps=args.taps, interval_ms=args.interval, log_output=args.log)


if __name__ == "__main__":
    main()
