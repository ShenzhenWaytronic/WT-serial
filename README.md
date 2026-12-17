# WTSerial Serial Communication Library

## Overview
WTSerial is a hardware abstraction and reliable communication framework designed for Arduino. It provides a flexible serial communication solution supporting hardware serial ports, software serial ports, and custom communication interfaces.

## Design Philosophy
1. **Hardware Abstraction**: Supports any communication method through the `SerialInterface` interface.
2. **Multiple Communication Modes**: Send-only, blocking acknowledgment, and retransmission mechanism.
3. **Clear API Design**: Easy to understand and use.
4. **Comprehensive Error Handling**: Provides explicit return values and error messages.

## Directory Structure

```
lib/
├── WTSerial/
│   ├── docs/              # Documentation directory
│   ├── Example/           # Example code
│   ├── WT2003H.cpp        # WT2003H module implementation
│   ├── WT2003H.h          # WT2003H module header file
│   ├── WT3000T.cpp        # WT3000T module implementation
│   ├── WT3000T.h          # WT3000T module header file
│   ├── WT4203A.cpp        # WT4203A TOF Sensor Module implementation
│   ├── WT4203A.h          # WT4203A TOF Sensor Module header file
│   ├── WTSerial.cpp       # WTSerial core implementation
│   ├── WTSerial.h         # WTSerial core header file
│   └── keywords.txt       # Arduino IDE keyword definitions
```

## Core Components

### 1. SerialInterface Hardware Abstraction Interface
Provides a unified communication interface supporting any communication method:
- `begin(long baudRate)` - Initialize the communication interface
- `read()` - Read one byte
- `write(uint8_t data)` - Write one byte
- `write(uint8_t* data, size_t len)` - Write multiple bytes
- `available()` - Check if data is available for reading
- `setTimeout(unsigned long timeout)` - Set timeout
- `millis()` - Get current time

### 2. Built-in Adapters
- `HardwareSerialAdapter` - Supports Arduino hardware serial ports
- `SoftwareSerialAdapter` - Supports software serial ports

### 3. WTSerial Core Class
Provides three communication modes:

#### Communication Mode 1: Send-only
```cpp
void send(uint8_t* data, uint16_t len);
```

#### Communication Mode 2: Blocking Wait for Acknowledgment
```cpp
bool sendWithAck(uint8_t* data, uint16_t len, uint8_t* expectedAck, uint16_t ackLen, unsigned long timeout = 1000);

bool sendWithAck(uint8_t* data, uint16_t len, AckVerifyCallback ackVerify, unsigned long timeout = 1000);
```

#### Communication Mode 3: With Retransmission Mechanism
```cpp
bool sendWithRetry(uint8_t* data, uint16_t len, uint8_t* expectedAck, uint16_t ackLen, int maxRetries = 3, unsigned long retryInterval = 500, unsigned long timeout = 1000);

bool sendWithRetry(uint8_t* data, uint16_t len, AckVerifyCallback ackVerify, int maxRetries = 3, unsigned long retryInterval = 500, unsigned long timeout = 1000);
```

#### Receive Function
```cpp
bool receive(uint8_t* buffer, uint16_t bufferSize, uint16_t& actualLen);
```

#### Streaming Sender
```cpp
// Create a streaming sender (dataLen is the data field length, excluding frame header, checksum, and frame tail)
WTSerialStreamer* streamer = serial.stream(dataLen);

// Send data (RAM)
streamer->write(data, len);

// Send data (Flash/PROGMEM)
streamer->write_P(flashData, len);

// End transmission (automatically calculates checksum and sends)
streamer->end();
delete streamer;
```

The streaming sender supports chunked transmission of large data and automatically calculates the checksum, making it suitable for scenarios requiring transmission of data exceeding the buffer size.

## Quick Start

### Basic Usage Example
```cpp
#include <Arduino.h>
#include "WTSerial.h"

// Use hardware serial port
HardwareSerialAdapter adapter(Serial);
WTSerial serial(adapter);

void setup() {
    serial.begin(9600);
    serial.setFrameFormat(WT_SERIAL_LEN_1BYTE, WT_SERIAL_VERIFY_SUM);
}

void loop() {
    // Send data
    uint8_t data[] = "Hello WTSerial";
    serial.send(data, sizeof(data));

    // Receive data
    uint8_t buffer[64];
    uint16_t len;
    if (serial.receive(buffer, sizeof(buffer), len)) {
        // Process received data
    }
}
```

### Reliable Communication Example
```cpp
// Send data and wait for acknowledgment
uint8_t txData[] = "Command";
uint8_t expectedAck[] = "ACK";
if (serial.sendWithAck(txData, sizeof(txData), expectedAck, sizeof(expectedAck))) {
    // Transmission succeeded and acknowledgment received
} else {
    // Transmission failed or timed out
}

// With retransmission mechanism
if (serial.sendWithRetry(txData, sizeof(txData), expectedAck, sizeof(expectedAck), 3, 500)) {
    // Transmission succeeded
} else {
    // All retries failed
}
```

## Advanced Features

### Custom Communication Interface
```cpp
class CustomSerialAdapter : public SerialInterface {
public:
    bool begin(long baudRate) override {
        // Custom initialization logic
        return true;
    }

    // Implement other interface methods...
};

// Use custom adapter
CustomSerialAdapter customAdapter;
WTSerial serial(customAdapter);
```

### Frame Format Settings
```cpp
// 1-byte length field, checksum verification
serial.setFrameFormat(WT_SERIAL_LEN_1BYTE, WT_SERIAL_VERIFY_SUM);

// 2-byte length field, CRC32 verification
serial.setFrameFormat(WT_SERIAL_LEN_2BYTE, WT_SERIAL_VERIFY_CRC32);
```

## Supported Modules

### WT2003H Audio Module
```cpp
#include <Arduino.h>
#include "WT2003H.h"

HardwareSerialAdapter adapter(Serial1);
WT2003H audio(adapter);

void setup() {
    audio.begin(9600);
    audio.setVolume(20);
    audio.playFileByIndexNumber(1);
}
```

### WT3000T Voice Synthesis Module
```cpp
#include <Arduino.h>
#include "WT3000T.h"

HardwareSerialAdapter adapter(Serial);
WT3000T tts(adapter);

void setup() {
    tts.begin(9600);
    tts.WT3000T_TTS_SetCoder(WT3000T_TTS_UTF8);
    tts.WT3000T_TTS_Trans("Hello, welcome to use the WTSerial library");
}
```

**Flash String Support**: Use the `F()` macro to place strings in Flash, saving RAM:
```cpp
tts.WT3000T_TTS_Trans(F("This is a long text; using the F() macro saves RAM memory"));
```

### WT4203A TOF Sensor Module
```cpp
#include <Arduino.h>
#include "WTSerial.h"
#include "WT4203A.h"

SoftwareSerialAdapter adapter(3, 4); // RX=D3, TX=D4
WT4203A tof(adapter);

void setup() {
    tof.begin(9600);                       // Module default 9600 8N1
    tof.setTriggerDistance(300);           // Trigger distance 300mm (with power-off memory)
    tof.setWorkMode(TOF_WORK_HIGH_SPEED);  // High-speed mode
}

void loop() {
    int16_t dist = tof.queryDistance();    // Real-time distance, unit: mm, -1=failure
    delay(500);
}
```

Available APIs:
- Configuration (all with power-off memory, returns `false`=parameter out of range or acknowledgment failed): `setTriggerDistance(mm)`, `setTriggerLevel(level)`, `setWorkMode(mode)`, `setLpInterval(unit)`, `crosstalkCalibrate()`
- Query (returns `-1` on failure): `queryDistance()`, `queryTriggerDistance()`, `queryTriggerLevel()`, `queryWorkMode()`, `queryLpInterval()`
- String query: `queryModuleInfo(buf, size)`, `queryProjectId(buf, size)`
- OUT trigger pin auxiliary (optional): `beginTriggerOut(pin)`, `readTriggerOut()`

Constants: `TOF_WORK_HIGH_SPEED/LOW_POWER/DEEP_SLEEP`, `TOF_LP_250MS~TOF_LP_1000MS`, `TOF_LEVEL_HIGH/LOW`

## Version History
- V1.1.0 (2026-01-30):
  - Added streaming sender `WTSerialStreamer`, supporting chunked transmission of large data
  - Added `write_P()` method, supporting Flash/PROGMEM strings
  - WT3000T_TTS_Trans supports `F()` macro, storing strings in Flash to save RAM
  - Optimized memory usage, reduced from ~2000 bytes heap to 32 bytes stack

- V1.0.0 (2026-01-30):
  - Initialized WTSerial serial communication library
  - Supports WT2003H audio module
  - Supports WT3000T TTS voice synthesis module
  - Provides three communication modes: send-only, blocking acknowledgment, and retransmission mechanism
  - Supports checksum verification

## License

This project is open-sourced under the [MIT License](LICENSE).


Copyright (c) 2025-2026 Shenzhen Waytronic Electronic Co., Ltd.(深圳唯创知音电子有限公司)
