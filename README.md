# ❄️ Clevo-Inferno-Tamer: Automatic EC Fan Control for Linux

Stop your Clevo laptop from thermal throttling or shutting down when the memory heats up! This utility translates the hardware `Fn+1` command into an automated Linux service that keeps your system cool.

## 🚀 Overview

Many Clevo-based laptops (like the NJx0MU series) have a manual "Full Speed" fan toggle (`Fn+1`). However, under high workloads, the BIOS doesn't always ramp up the fan fast enough. **Clevo-Inferno-Tamer** bridges this gap by monitoring your CPU temperature and automatically engaging the "Full Speed" mode via the Embedded Controller (EC) when needed.

## ✨ Features

- **Direct EC Control**: Uses low-level I/O port communication to talk to the laptop's microcontroller.
- **Smart Hysteresis**: Prevents the fan from toggling too fast (e.g., ON at 70°C, OFF at 60°C).
- **Lightweight Daemon**: Written in C (driver) and Python (monitor) for minimal overhead.
- **Systemd Integration**: Runs as a reliable system service that starts at boot.

## 🛠️ Installation

### 1. Prerequisites
You need a C compiler and standard build tools:
```bash
sudo apt update
sudo apt install build-essential python3
```

### 2. Build and Install
```bash
git clone https://github.com/USER_NAME/Clevo-Inferno-Tamer.git
cd Clevo-Inferno-Tamer
make
sudo make install
```

### 3. Start the Service
```bash
sudo systemctl enable --now fan-control.service
```

## ⚙️ Configuration

You can customize the temperature thresholds in `/usr/local/bin/fan_monitor.py`:

```python
TEMP_HIGH = 70  # Activation temp (°C)
TEMP_LOW = 60   # Return to automatic temp (°C)
CHECK_INTERVAL = 5 # Check every N seconds
```

## ⚠️ Disclaimer

Directly writing to the Embedded Controller (EC) carries risks. While this utility is based on reverse-engineered registers (0x99) used by the Clevo community, use it at your own risk. Ensure your `hwmon` paths are correct for your specific model.

---
*Created by [smith-3](https://github.com/smith-3) with ❤️*
