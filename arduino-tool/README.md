# Arduino Tool

Arduino CLI Automation Tool - Automatically install Arduino CLI, compile and upload sketches.

## Features

- Auto-download and install Arduino CLI
- Manage board installation and configuration
- Manage library installation
- Compile and upload Arduino sketches
- Serial port detection and management
- Error message parsing (shows file and line number)

## Installation

### 1. Install Python Dependencies

```bash
cd arduino-tool
pip install -r requirements.txt
```

### 2. (Optional) Add to System PATH

To run the tool from any location, add `arduino-tool` directory to your system PATH.

## Quick Start

### Step 1: Setup Environment

First time setup downloads and installs Arduino CLI:

```bash
python arduino_init.py --setup
```

This will:
1. Download and install Arduino CLI
2. Initialize configuration
3. Update board and library indices

### Step 2: Install Required Boards

Install the board platform you need:

```bash
# Install Arduino AVR (Uno, Nano, etc.)
arduino-cli core install arduino:avr

# Install ESP8266
arduino-cli core install esp8266:esp8266

# Install ESP32
arduino-cli core install esp32:esp32
```

### Step 3: Install Libraries

Copy your library to Arduino libraries directory:

```bash
# For WTSerial library (Windows)
python -c "import shutil, os; \
  src='d:/Desktop/GITEE/wtserial'; \
  dst='C:/Users/Administrator/Documents/Arduino/libraries/WTSerial'; \
  os.makedirs(dst, exist_ok=True); \
  [shutil.copy(f'{src}/{f}', f'{dst}/{f}') for f in \
   ['WTSerial.h','WTSerial.cpp','WT2003H.h','WT2003H.cpp','WT3000T.h','WT3000T.cpp','keywords.txt']]"
```

### Step 4: List Available Ports

```bash
python arduino_init.py --list-ports
```

Output:
```
Available ports:
------------------------------------------------------------
  COM3: USB 串行设备 (COM3)
  COM29: USB 串行设备 (COM29)
------------------------------------------------------------
```

### Step 5: Compile

```bash
# Use board ID
python arduino_init.py --board uno --compile ./sketch

# Use full FQBN
python arduino_init.py --board-fqbn arduino:avr:uno --compile ./sketch

# Verbose output
python arduino_init.py --board uno --compile ./sketch --verbose
```

### Step 6: Upload

```bash
# Specify port
python arduino_init.py --board uno --port COM29 --upload ./sketch

# Auto-detect port
python arduino_init.py --board uno --upload ./sketch
```

## Commands Reference

### List Commands

| Command | Description |
|---------|-------------|
| `--list-ports` | List available serial ports |
| `--list-boards` | List installed boards |
| `--list-supported-boards` | List all supported boards from config |

### Compile Commands

| Command | Description |
|---------|-------------|
| `-b, --board <ID>` | Board ID from config (e.g., uno, nano) |
| `--board-fqbn <FQBN>` | Board fully qualified name |
| `--compile` | Compile sketch only |
| `--upload` | Compile and upload to board |
| `-p, --port <PORT>` | Serial port (required for upload) |
| `-v, --verbose` | Verbose output |
| `--show-warnings` | Show compilation warnings |

## Supported Boards

```
uno: Arduino Uno (arduino:avr:uno)
nano: Arduino Nano (arduino:avr:nano)
mega2560: Arduino Mega 2560 (arduino:avr:mega)
esp8266_generic: ESP8266 (Generic) (esp8266:esp8266:generic)
esp8266_nodemcu: ESP8266 NodeMCU (esp8266:esp8266:nodemcu)
esp32_dev: ESP32 Dev Module (esp32:esp32:esp32)
esp32_s3_dev: ESP32-S3 Dev Module (esp32:esp32:esp32s3)
teensy41: Teensy 4.1 (teensy:avr:teensy41)
```

Edit `boards_config.json` to add more boards.

## Error Output

When compilation fails, formatted error messages are displayed:

```
============================================================
Compilation issues:
============================================================
1. [ERROR] sketch\MySketch.ino:10:3
   expected ';' before 'delay'

2. [WARN] sketch\MySketch.ino:15:2
   this statement may fall through [-Werror=implicit-fallthrough=]
```

## Directory Structure

```
arduino-tool/
├── arduino_init.py      # Main script
├── boards_config.json   # Board configuration
├── requirements.txt     # Python dependencies
└── README.md            # This document
```

## Example Workflow

```bash
# 1. Setup environment
python arduino_init.py --setup

# 2. List available ports
python arduino_init.py --list-ports

# 3. Install board (if not installed)
arduino-cli core install arduino:avr

# 4. Install library (for WTSerial)
python -c "import shutil, os; \
  os.makedirs('C:/Users/Admin/Documents/Arduino/libraries/WTSerial', exist_ok=True); \
  [shutil.copy(f'../../{f}', f'libraries/WTSerial/{f}') for f in \
   ['WTSerial.h','WTSerial.cpp','WT2003H.h','WT2003H.cpp','WT3000T.h','WT3000T.cpp']]"

# 5. Compile and upload
python arduino_init.py --board uno --port COM29 --upload ../examples/ReceiveTest
```

## FAQ

### Q: arduino-cli not found

A: Run `python arduino_init.py --setup` first to install it.

### Q: Port not found

A: Use `--list-ports` to see available ports, or specify with `--port`.

### Q: Slow compilation

A: First compilation downloads compiler tools. Subsequent compilations use cached files.

### Q: Library not found

A: Install the library to your Arduino libraries directory:
`C:\Users\<username>\Documents\Arduino\libraries\`

### Q: Add custom board

A: Edit `boards_config.json` to add your board configuration.

## Technical Details

This tool uses [Arduino CLI](https://github.com/arduino/arduino-cli) for compilation and upload.

- Official Website: https://www.arduino.cc/pro/cli
- GitHub: https://github.com/arduino/arduino-cli
- Documentation: https://arduino.github.io/arduino-cli/latest/
