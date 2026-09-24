# WTSerial 串口通信库

## 概述
WTSerial是一个为Arduino设计的硬件抽象与可靠通信框架，提供了灵活的串口通信解决方案，支持硬件串口、软件串口以及自定义通信接口。

## 设计理念
1. **硬件抽象**：通过`SerialInterface`接口支持任意通信方式
2. **多种通信模式**：只发不收、阻塞确认、带重发机制
3. **清晰的API设计**：易于理解和使用
4. **完善的错误处理**：提供明确的返回值和错误信息

## 目录结构

```
lib/
├── WTSerial/
│   ├── docs/              # 文档目录
│   ├── Example/           # 示例代码
│   ├── WT2003H.cpp        # WT2003H模块实现
│   ├── WT2003H.h          # WT2003H模块头文件
│   ├── WT3000T.cpp        # WT3000T模块实现
│   ├── WT3000T.h          # WT3000T模块头文件
│   ├── WT4203A.cpp        # WT4203A TOF传感模组实现
│   ├── WT4203A.h          # WT4203A TOF传感模组头文件
│   ├── WTSerial.cpp       # WTSerial核心实现
│   ├── WTSerial.h         # WTSerial核心头文件
│   └── keywords.txt       # Arduino IDE关键字定义
```

## 核心组件

### 1. SerialInterface 硬件抽象接口
提供统一的通信接口，支持任意通信方式：
- `begin(long baudRate)` - 初始化通信接口
- `read()` - 读取一个字节
- `write(uint8_t data)` - 写入一个字节
- `write(uint8_t* data, size_t len)` - 写入多个字节
- `available()` - 检查是否有数据可读
- `setTimeout(unsigned long timeout)` - 设置超时
- `millis()` - 获取当前时间

### 2. 内置适配器
- `HardwareSerialAdapter` - 支持Arduino硬件串口
- `SoftwareSerialAdapter` - 支持软件串口

### 3. WTSerial核心类
提供三种通信模式：

#### 通信模式1: 只发不收
```cpp
void send(uint8_t* data, uint16_t len);
```

#### 通信模式2: 阻塞等待确认
```cpp
bool sendWithAck(uint8_t* data, uint16_t len, uint8_t* expectedAck, uint16_t ackLen, unsigned long timeout = 1000);

bool sendWithAck(uint8_t* data, uint16_t len, AckVerifyCallback ackVerify, unsigned long timeout = 1000);
```

#### 通信模式3: 带重发机制
```cpp
bool sendWithRetry(uint8_t* data, uint16_t len, uint8_t* expectedAck, uint16_t ackLen, int maxRetries = 3, unsigned long retryInterval = 500, unsigned long timeout = 1000);

bool sendWithRetry(uint8_t* data, uint16_t len, AckVerifyCallback ackVerify, int maxRetries = 3, unsigned long retryInterval = 500, unsigned long timeout = 1000);
```

#### 接收功能
```cpp
bool receive(uint8_t* buffer, uint16_t bufferSize, uint16_t& actualLen);
```

#### 流式发送器
```cpp
// 创建流式发送器（dataLen 为数据区长度，不包括帧头、校验和、帧尾）
WTSerialStreamer* streamer = serial.stream(dataLen);

// 发送数据（RAM）
streamer->write(data, len);

// 发送数据（Flash/PROGMEM）
streamer->write_P(flashData, len);

// 结束发送（自动计算校验和并发送）
streamer->end();
delete streamer;
```

流式发送器支持分块发送大数据，自动计算校验和，非常适合需要发送超过缓冲区大小的数据场景。

## 快速开始

### 基本使用示例
```cpp
#include <Arduino.h>
#include "WTSerial.h"

// 使用硬件串口
HardwareSerialAdapter adapter(Serial);
WTSerial serial(adapter);

void setup() {
    serial.begin(9600);
    serial.setFrameFormat(WT_SERIAL_LEN_1BYTE, WT_SERIAL_VERIFY_SUM);
}

void loop() {
    // 发送数据
    uint8_t data[] = "Hello WTSerial";
    serial.send(data, sizeof(data));

    // 接收数据
    uint8_t buffer[64];
    uint16_t len;
    if (serial.receive(buffer, sizeof(buffer), len)) {
        // 处理接收的数据
    }
}
```

### 可靠通信示例
```cpp
// 发送数据并等待确认
uint8_t txData[] = "Command";
uint8_t expectedAck[] = "ACK";
if (serial.sendWithAck(txData, sizeof(txData), expectedAck, sizeof(expectedAck))) {
    // 发送成功并收到确认
} else {
    // 发送失败或超时
}

// 带重发机制
if (serial.sendWithRetry(txData, sizeof(txData), expectedAck, sizeof(expectedAck), 3, 500)) {
    // 发送成功
} else {
    // 所有重试失败
}
```

## 高级特性

### 自定义通信接口
```cpp
class CustomSerialAdapter : public SerialInterface {
public:
    bool begin(long baudRate) override {
        // 自定义初始化逻辑
        return true;
    }

    // 实现其他接口方法...
};

// 使用自定义适配器
CustomSerialAdapter customAdapter;
WTSerial serial(customAdapter);
```

### 帧格式设置
```cpp
// 1字节长度字段，求和校验
serial.setFrameFormat(WT_SERIAL_LEN_1BYTE, WT_SERIAL_VERIFY_SUM);

// 2字节长度字段，CRC32校验
serial.setFrameFormat(WT_SERIAL_LEN_2BYTE, WT_SERIAL_VERIFY_CRC32);
```

## 支持的模块

### WT2003H 音频模块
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

### WT3000T 语音合成模块
```cpp
#include <Arduino.h>
#include "WT3000T.h"

HardwareSerialAdapter adapter(Serial);
WT3000T tts(adapter);

void setup() {
    tts.begin(9600);
    tts.WT3000T_TTS_SetCoder(WT3000T_TTS_UTF8);
    tts.WT3000T_TTS_Trans("你好，欢迎使用WTSerial库");
}
```

**Flash 字符串支持**：使用 `F()` 宏将字符串放在 Flash 中，节省 RAM：
```cpp
tts.WT3000T_TTS_Trans(F("这是一段很长的文本，使用 F() 宏可以节省 RAM 内存"));
```

### WT4203A TOF 传感模组
```cpp
#include <Arduino.h>
#include "WTSerial.h"
#include "WT4203A.h"

SoftwareSerialAdapter adapter(3, 4); // RX=D3, TX=D4
WT4203A tof(adapter);

void setup() {
    tof.begin(9600);                       // 模组默认 9600 8N1
    tof.setTriggerDistance(300);           // 触发亮灯距离 300mm（带断电记忆）
    tof.setWorkMode(TOF_WORK_HIGH_SPEED);  // 高速模式
}

void loop() {
    int16_t dist = tof.queryDistance();    // 实时距离，单位 mm，-1=失败
    delay(500);
}
```

可用 API：
- 配置（均带断电记忆，返回 `false`=参数越界或应答失败）：`setTriggerDistance(mm)`、`setTriggerLevel(level)`、`setWorkMode(mode)`、`setLpInterval(unit)`、`crosstalkCalibrate()`
- 查询（失败返回 `-1`）：`queryDistance()`、`queryTriggerDistance()`、`queryTriggerLevel()`、`queryWorkMode()`、`queryLpInterval()`
- 字符串查询：`queryModuleInfo(buf, size)`、`queryProjectId(buf, size)`
- OUT 触发脚辅助（可选）：`beginTriggerOut(pin)`、`readTriggerOut()`

常量：`TOF_WORK_HIGH_SPEED/LOW_POWER/DEEP_SLEEP`、`TOF_LP_250MS~TOF_LP_1000MS`、`TOF_LEVEL_HIGH/LOW`

## 版本历史
- V1.1.0 (2026-01-30):
  - 新增流式发送器 `WTSerialStreamer`，支持分块发送大数据
  - 新增 `write_P()` 方法，支持 Flash/PROGMEM 字符串
  - WT3000T_TTS_Trans 支持 F() 宏，字符串存放在 Flash，节省 RAM
  - 优化内存占用，从 ~2000 字节 heap 降至 32 字节 stack

- V1.0.0 (2026-01-30):
  - 初始化 WTSerial 串口通信库
  - 支持 WT2003H 音频模块
  - 支持 WT3000T TTS 语音合成模块
  - 提供三种通信模式：只发不收、阻塞确认、带重发机制
  - 支持求和校验

## 许可证 / License

本项目基于 [MIT License](LICENSE) 开源。

This project is licensed under the [MIT License](LICENSE).

Copyright (c) 2025-2026 Shenzhen Waytronic Electronic Co., Ltd. (深圳唯创知音电子有限公司)
