#!/usr/bin/env python3
"""
Fan Monitor - Automatic fan control for Clevo laptops

Monitors CPU temperature and activates maximum fan speed when temperature
exceeds a threshold. Uses hysteresis to prevent rapid fan toggling.

Configuration:
    TEMP_HIGH: Temperature (°C) to activate max fan speed
    TEMP_LOW: Temperature (°C) to return to auto fan control
    CHECK_INTERVAL: Seconds between temperature checks
"""

import subprocess
import time
import sys
import os
import signal

# Configuration
TEMP_HIGH = 70  # Activate max fan at this temperature
TEMP_LOW = 60   # Return to auto below this temperature
CHECK_INTERVAL = 5  # Check every 5 seconds

# Path to temperature sensor (coretemp)
TEMP_PATH = "/sys/class/hwmon/hwmon5/temp1_input"

# Path to fan control utility
CLEVO_FAN_PATH = "/usr/local/bin/clevo_fan"

# State
fan_is_max = False
running = True


def signal_handler(sig, frame):
    """Handle shutdown signals gracefully."""
    global running
    print("\nShutting down fan monitor...")
    running = False


def get_temperature():
    """Read current CPU temperature in Celsius."""
    try:
        with open(TEMP_PATH, 'r') as f:
            # Temperature is in millidegrees Celsius
            temp_milli = int(f.read().strip())
            return temp_milli / 1000.0
    except (IOError, ValueError) as e:
        print(f"Error reading temperature: {e}", file=sys.stderr)
        return None


def set_fan_mode(mode: str) -> bool:
    """Set fan mode using clevo_fan utility."""
    try:
        result = subprocess.run(
            [CLEVO_FAN_PATH, mode],
            capture_output=True,
            text=True,
            timeout=10
        )
        if result.returncode != 0:
            print(f"Error setting fan to {mode}: {result.stderr}", file=sys.stderr)
            return False
        return True
    except subprocess.TimeoutExpired:
        print(f"Timeout setting fan to {mode}", file=sys.stderr)
        return False
    except FileNotFoundError:
        print(f"Fan control utility not found: {CLEVO_FAN_PATH}", file=sys.stderr)
        return False


def main():
    global fan_is_max, running

    # Set up signal handlers
    signal.signal(signal.SIGINT, signal_handler)
    signal.signal(signal.SIGTERM, signal_handler)

    # Verify temperature sensor exists
    if not os.path.exists(TEMP_PATH):
        print(f"Error: Temperature sensor not found at {TEMP_PATH}", file=sys.stderr)
        print("Please update TEMP_PATH in the configuration.", file=sys.stderr)
        sys.exit(1)

    # Verify fan control utility exists
    if not os.path.exists(CLEVO_FAN_PATH):
        print(f"Error: Fan control utility not found at {CLEVO_FAN_PATH}", file=sys.stderr)
        print("Please install clevo_fan first.", file=sys.stderr)
        sys.exit(1)

    print(f"Fan Monitor started")
    print(f"  High threshold: {TEMP_HIGH}°C")
    print(f"  Low threshold: {TEMP_LOW}°C")
    print(f"  Check interval: {CHECK_INTERVAL}s")
    print(f"  Temperature sensor: {TEMP_PATH}")

    while running:
        temp = get_temperature()
        
        if temp is not None:
            if temp >= TEMP_HIGH and not fan_is_max:
                print(f"Temperature {temp:.1f}°C >= {TEMP_HIGH}°C - Activating max fan")
                if set_fan_mode("max"):
                    fan_is_max = True
            elif temp <= TEMP_LOW and fan_is_max:
                print(f"Temperature {temp:.1f}°C <= {TEMP_LOW}°C - Returning to auto")
                if set_fan_mode("auto"):
                    fan_is_max = False

        time.sleep(CHECK_INTERVAL)

    # Clean shutdown - return to auto mode
    if fan_is_max:
        print("Returning fan to auto mode before exit...")
        set_fan_mode("auto")

    print("Fan monitor stopped.")


if __name__ == "__main__":
    main()
