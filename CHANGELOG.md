# CHANGELOG / 版本变更记录

All notable changes to this project will be documented in this file.
本项目所有重大变更都将记录在此文件中。

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).
格式遵循 Keep a Changelog 规范，并采用语义化版本控制。

## [1.2.0] - 2026-09-03

### Added / 新增

- **WT4203A Module / WT4203A TOF 传感模组**
  - WT4203A dToF ranging module driver (binary frame protocol, 2-byte length + sum check) / WT4203A dToF 测距模组驱动（二进制帧协议，2 字节长度 + 累加和校验）
  - Configuration with power-down memory: trigger distance / trigger level / work mode / low-power interval / crosstalk calibration / 带断电记忆的配置指令：触发距离、触发电平、工作模式、低功耗检测间隔、串扰标定
  - Queries: real-time distance, trigger distance, trigger level, work mode, low-power interval / 查询指令：实时距离、触发距离、触发电平、工作模式、低功耗检测间隔
  - String queries: module info, project ID / 字符串查询：模块信息、工程编号
  - Optional OUT trigger pin helper (Arduino only) / 可选 OUT 触发脚辅助（仅 Arduino）
  - Example sketch ExampleForWT4203A / 示例代码 ExampleForWT4203A

### Fixed / 修复

- Moved receive state machine `frameLen`/`lenHigh` from function-level statics to member variables, preventing cross-instance corruption when multiple modules receive concurrently / 接收状态机 `frameLen`/`lenHigh` 由函数级静态变量改为成员变量，避免多模块并发接收时互相干扰

## [1.1.0] - 2026-01-30

### Added / 新增

- **WTSerial Streamer / 流式发送器**
  - WTSerialStreamer class supporting chunked data transmission / 支持分块数据传输的流式发送器类
  - write() method for RAM data / write() 方法发送 RAM 数据
  - write_P() method for Flash/PROGMEM data / write_P() 方法发送 Flash 数据
  - Auto checksum calculation and frame ending / 自动计算校验和并结束帧
  - Significantly reduced memory usage (~2000 bytes heap -> 32 bytes stack) / 大幅降低内存占用

- **WT3000T Module / WT3000T 模块**
  - F() macro support for WT3000T_TTS_Trans() / 支持 F() 宏
  - Flash string storage to save RAM / Flash 字符串存储，节省 RAM
  - Optimized for large text transmission (>255 bytes) / 优化大文本传输

### Changed / 变更

- WT3000T_TTS_Trans now supports both RAM and Flash strings / WT3000T_TTS_Trans 现在同时支持 RAM 和 Flash 字符串
- Eliminated double malloc in WT3000T_Send / 消除 WT3000T_Send 中的双重 malloc
- Improved memory efficiency / 提升内存效率

### Fixed / 修复

- Fixed type redefinition in Arduino environment / 修复 Arduino 环境下的类型重定义问题

## [1.0.0] - 2025-01-30

### Added / 新增

- **Core Framework (WTSerial) / 核心框架**
  - SerialInterface hardware abstraction layer / 串口硬件抽象接口层
  - Three communication modes / 三种通信模式:
    - Fire-and-forget (send only) / 只发不收
    - Blocking acknowledgment / 阻塞确认
    - Retry mechanism with configurable attempts / 带重发机制
  - Frame format support / 帧格式支持:
    - Configurable length field (1-byte or 2-byte) / 可变长度字段
    - Checksum types: Sum check, CRC32 (TODO) / 校验类型
  - Built-in adapters / 内置适配器:
    - HardwareSerialAdapter for Arduino hardware serial / 硬件串口适配器
    - SoftwareSerialAdapter for software serial / 软件串口适配器
  - Receive state machine with timeout handling / 带超时的接收状态机

- **Module Drivers / 模块驱动**
  - WT2003H audio module driver / WT2003H 音频模块驱动
  - WT3000T TTS speech synthesis module driver / WT3000T TTS 语音合成模块驱动

- **Documentation / 文档**
  - README.md with API documentation and examples / API 文档和示例
  - WORKFLOW.md for team development process / 团队开发流程文档
  - CLAUDE.md for AI assistant configuration / AI 助手配置
  - keywords.txt for Arduino IDE syntax highlighting / IDE 语法高亮

- **Examples / 示例代码**
  - ExampleForWT2003H: Audio playback example / 音频播放示例
  - ExampleForWT3000T: TTS speech synthesis example / 语音合成示例
  - ReceiveTest: Data reception test example / 数据接收测试示例

### Changed / 变更

- Initial project structure setup / 初始化项目结构
- All code designed for synchronous/non-blocking operation / 同步/非阻塞设计
- API designed for clarity and ease of use / 清晰的 API 设计

### Fixed / 修复

- Static variable issues in receive state machine (converted to member variables) / 修复状态机静态变量问题

### Security / 安全

- Memory safety improvements with proper allocation checks / 内存安全优化

## [0.1.0] - 2025-12-03

### Added / 新增

- Initial version with basic framework structure / 初始版本，基础框架结构

---

[1.2.0]: https://gitee.com/shenzhenweichuangzhiyindianzi/wt-serial/releases/tag/v1.2.0
[1.1.0]: https://gitee.com/shenzhenweichuangzhiyindianzi/wt-serial/releases/tag/v1.1.0
[1.0.0]: https://gitee.com/shenzhenweichuangzhiyindianzi/wt-serial/releases/tag/v1.0.0
[0.1.0]: https://gitee.com/shenzhenweichuangzhiyindianzi/wt-serial/releases/tag/v0.1.0
