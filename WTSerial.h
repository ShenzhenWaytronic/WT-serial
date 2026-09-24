/**
 * @file WTSerial.h
 * @author Zhou Gang (835825500@qq.com)
 * @brief WT 串口通信库 - 硬件抽象与可靠通信框架
 * @version 0.2
 * @date 2025-12-05
 * @copyright Copyright (c) 2025 Waytronic Technology Co., Ltd.
 *
 * 设计理念：
 * 1. 硬件抽象：通过SerialInterface接口支持任意通信方式
 * 2. 多种通信模式：只发不收、阻塞确认、带重发机制
 * 3. 清晰的API设计：易于理解和使用
 * 4. 完善的错误处理：提供明确的返回值和错误信息
 */
#ifndef WTSerial_h
#define WTSerial_h

#include <stddef.h> // 包含size_t的定义
#include <stdint.h>

// ****************************************
// 类型定义 - 提高通用性
// ****************************************
#ifdef __cplusplus
extern "C"
{
#endif

// 非 Arduino 环境下定义类型
#ifndef ARDUINO
    typedef unsigned char uint8_t;
    typedef unsigned long uint32_t;
    typedef long long int64_t;
#endif

#ifdef __cplusplus
}
#endif

// ****************************************
// 公共枚举与常量定义
// ****************************************

/**
 * @brief 帧长度字段的字节数
 */
typedef enum
{
    WT_SERIAL_LEN_1BYTE = 1, // 1字节长度 (0-255)
    WT_SERIAL_LEN_2BYTE = 2  // 2字节长度 (0-65535)
} WTSerialLenByteLen;

/**
 * @brief 校验方式
 */
typedef enum
{
    WT_SERIAL_VERIFY_SUM = 0, // 简单求和校验
    WT_SERIAL_VERIFY_CRC32    // CRC32校验
} WTSerialVerify;

/**
 * @brief 通信标志字节
 */
typedef enum
{
    WT_SERIAL_START_BYTE = 0x7E, // 帧起始标志
    WT_SERIAL_END_BYTE = 0xEF    // 帧结束标志
} WTSerialFlagByte;

/**
 * @brief 接收状态机状态
 */
typedef enum
{
    WT_SERIAL_STATE_WAIT_START = 0, // 等待起始字节
    WT_SERIAL_STATE_READ_LEN,       // 读取长度字段
    WT_SERIAL_STATE_READ_DATA,      // 读取数据字段
    WT_SERIAL_STATE_VERIFY,         // 校验数据
    WT_SERIAL_STATE_COMPLETE        // 帧接收完成
} WTSerialState;

// ****************************************
// 硬件抽象接口 - 支持任意通信方式
// ****************************************

/**
 * @brief 串行通信接口
 * 用户可以通过实现此接口支持任意通信方式（硬件串口、软件串口、其他总线等）
 */
class SerialInterface
{
  public:
    virtual ~SerialInterface() = default;

    /**
     * @brief 初始化通信接口
     * @param baudRate 波特率
     * @return true 初始化成功
     * @return false 初始化失败
     */
    virtual bool begin(long baudRate) = 0;

    /**
     * @brief 读取一个字节的数据
     * @return int 读取到的字节（0-255），-1表示无数据
     */
    virtual int read() = 0;

    /**
     * @brief 写入一个字节的数据
     * @param data 要写入的字节
     */
    virtual void write(uint8_t data) = 0;

    /**
     * @brief 写入多个字节的数据
     * @param data 数据缓冲区指针
     * @param len 数据长度
     */
    virtual void write(uint8_t* data, size_t len) = 0;

    /**
     * @brief 检查是否有数据可读
     * @return true 有数据可读
     * @return false 无数据可读
     */
    virtual bool available() = 0;

    /**
     * @brief 设置读取超时时间
     * @param timeout 超时时间（毫秒）
     */
    virtual void setTimeout(unsigned long timeout) = 0;

    /**
     * @brief 获取当前时间戳（用于超时计算）
     * @return unsigned long 当前时间（毫秒）
     */
    virtual unsigned long millis() = 0;
};

// ****************************************
// 内置适配器实现 - 方便用户直接使用
// ****************************************

#ifdef ARDUINO

// 仅在Arduino环境下才包含Arduino头文件
#include <Arduino.h>

/**
 * @brief Arduino硬件串口适配器
 */
class HardwareSerialAdapter : public SerialInterface
{
  public:
    /**
     * @brief 构造函数
     * @param serial Arduino硬件串口实例（如Serial, Serial1等）
     */
    explicit HardwareSerialAdapter(HardwareSerial& serial) : serial_(serial) {}

    bool begin(long baudRate) override
    {
        serial_.begin(baudRate);
        return true;
    }

    int read() override { return serial_.read(); }

    void write(uint8_t data) override { serial_.write(data); }

    void write(uint8_t* data, size_t len) override { serial_.write(data, len); }

    bool available() override { return serial_.available(); }

    void setTimeout(unsigned long timeout) override { serial_.setTimeout(timeout); }

    unsigned long millis() override { return ::millis(); }

  private:
    HardwareSerial& serial_;
};

#if defined(__AVR__) || defined(ESP8266) || defined(ARDUINO_ARCH_ESP32)
#include <SoftwareSerial.h> // 包含SoftwareSerial头文件

/**
 * @brief Arduino软件串口适配器
 */
class SoftwareSerialAdapter : public SerialInterface
{
  public:
    /**
     * @brief 构造函数
     * @param rxPin 接收引脚
     * @param txPin 发送引脚
     */
    SoftwareSerialAdapter(uint16_t rxPin, uint16_t txPin) : serial_(rxPin, txPin) {}

    bool begin(long baudRate) override
    {
        serial_.begin(baudRate);
        return true;
    }

    int read() override { return serial_.read(); }

    void write(uint8_t data) override { serial_.write(data); }

    void write(uint8_t* data, size_t len) override { serial_.write(data, len); }

    bool available() override { return serial_.available(); }

    void setTimeout(unsigned long timeout) override { serial_.setTimeout(timeout); }

    unsigned long millis() override { return ::millis(); }

  private:
    SoftwareSerial serial_;
};
#endif

#endif // ARDUINO

// ****************************************
// 回调函数类型定义
// ****************************************

/**
 * @brief 确认包校验回调函数类型
 * @param receivedData 收到的完整数据包
 * @param dataLen 收到的数据包长度
 * @return true 确认包符合预期
 * @return false 确认包不符合预期
 */
typedef bool (*AckVerifyCallback)(uint8_t* receivedData, uint16_t dataLen);

// ****************************************
// 核心通信类 - 实现可靠通信功能
// ****************************************

/**
 * @brief WT串口通信核心类
 * 提供三种通信模式：只发不收、阻塞等待确认、带重发机制
 */
class WTSerial
{
  public:
    /**
     * @brief 构造函数
     * @param serial SerialInterface实例，用于实际的通信操作
     */
    explicit WTSerial(SerialInterface& serial);

    /**
     * @brief 初始化通信
     * @param baudRate 波特率
     * @return true 初始化成功
     * @return false 初始化失败
     */
    bool begin(long baudRate);

    /**
     * @brief 设置帧格式
     * @param lenByteLen 长度字段的字节数
     * @param verify 校验方式
     */
    void setFrameFormat(WTSerialLenByteLen lenByteLen, WTSerialVerify verify);

    // ****************************************
    // 通信模式1: 只发不收
    // ****************************************

    /**
     * @brief 发送数据（只发不收，无确认）
     * @param data 要发送的数据缓冲区
     * @param len 数据长度
     */
    void send(uint8_t* data, uint16_t len);

    // ****************************************
    // 通信模式2: 阻塞等待确认
    // ****************************************

    /**
     * @brief 发送数据并阻塞等待确认
     * @param data 要发送的数据缓冲区
     * @param len 数据长度
     * @param expectedAck 预期的确认包
     * @param ackLen 确认包长度
     * @param timeout 超时时间（毫秒），默认1000ms
     * @return true 发送成功并收到正确的确认
     * @return false 发送失败或超时或收到错误的确认
     */
    bool sendWithAck(uint8_t* data,
                     uint16_t len,
                     uint8_t* expectedAck,
                     uint16_t ackLen,
                     unsigned long timeout = 1000);

    // ****************************************
    // 通信模式2: 阻塞等待确认（回调函数版本）
    // ****************************************

    /**
     * @brief 发送数据并阻塞等待确认（使用回调函数验证）
     * @param data 要发送的数据缓冲区
     * @param len 数据长度
     * @param ackVerify 确认包校验回调函数
     * @param timeout 超时时间（毫秒），默认1000ms
     * @return true 发送成功并收到正确的确认
     * @return false 发送失败或超时或收到错误的确认
     */
    bool sendWithAck(uint8_t* data,
                     uint16_t len,
                     AckVerifyCallback ackVerify,
                     unsigned long timeout = 1000);

    // ****************************************
    // 通信模式3: 带重发机制的可靠通信
    // ****************************************

    /**
     * @brief 发送数据并带重发机制
     * @param data 要发送的数据缓冲区
     * @param len 数据长度
     * @param expectedAck 预期的确认包
     * @param ackLen 确认包长度
     * @param maxRetries 最大重试次数，默认3次
     * @param retryInterval 重试间隔（毫秒），默认500ms
     * @param timeout 每次等待确认的超时时间（毫秒），默认1000ms
     * @return true 发送成功并收到正确的确认
     * @return false 达到最大重试次数仍失败
     */
    bool sendWithRetry(uint8_t* data,
                       uint16_t len,
                       uint8_t* expectedAck,
                       uint16_t ackLen,
                       int maxRetries = 3,
                       unsigned long retryInterval = 500,
                       unsigned long timeout = 1000);

    // ****************************************
    // 通信模式3: 带重发机制的可靠通信（回调函数版本）
    // ****************************************

    /**
     * @brief 发送数据并带重发机制（使用回调函数验证）
     * @param data 要发送的数据缓冲区
     * @param len 数据长度
     * @param ackVerify 确认包校验回调函数
     * @param maxRetries 最大重试次数，默认3次
     * @param retryInterval 重试间隔（毫秒），默认500ms
     * @param timeout 每次等待确认的超时时间（毫秒），默认1000ms
     * @return true 发送成功并收到正确的确认
     * @return false 达到最大重试次数仍失败
     */
    bool sendWithRetry(uint8_t* data,
                       uint16_t len,
                       AckVerifyCallback ackVerify,
                       int maxRetries = 3,
                       unsigned long retryInterval = 500,
                       unsigned long timeout = 1000);

    // ****************************************
    // 接收功能
    // ****************************************

    /**
     * @brief 接收数据
     * @param buffer 接收缓冲区
     * @param bufferSize 缓冲区大小
     * @param actualLen 实际接收到的数据长度（输出参数）
     * @return true 接收到完整的帧
     * @return false 未接收到完整的帧或缓冲区溢出
     */
    bool receive(uint8_t* buffer, uint16_t bufferSize, uint16_t& actualLen);

    // ****************************************
    // 流式发送功能
    // ****************************************

    /**
     * @brief 流式发送器 - 支持分块发送、大数据、Flash 字符串
     *
     * 使用方式：
     *   auto streamer = serial.stream(dataLen);  // 创建流式发送器
     *   streamer.write(header, headerLen);       // 发送任意数据块
     *   streamer.write_P(flashData, dataLen);    // 从 Flash 发送
     *   streamer.end();                          // 结束并自动发送校验和、结束字节
     */
    class WTSerialStreamer
    {
      public:
        /**
         * @brief 析构函数 - 自动调用 end() 完成发送
         */
        ~WTSerialStreamer() { end(); }

        /**
         * @brief 发送单个字节（RAM）
         * @param data 要发送的字节
         */
        void write(uint8_t data);

        /**
         * @brief 发送多个字节（RAM）
         * @param data 数据缓冲区指针
         * @param len 数据长度
         */
        void write(const uint8_t* data, size_t len);

        /**
         * @brief 发送多个字节（Flash/PROGMEM）
         * @param data Flash 中的数据指针
         * @param len 数据长度
         */
        void write_P(const char* data, size_t len);

        /**
         * @brief 结束发送 - 自动计算校验和、发送校验和和结束字节
         */
        void end();

        /**
         * @brief 放弃发送 - 不发送校验和和结束字节
         */
        void abort();

      private:
        friend class WTSerial;
        WTSerialStreamer(WTSerial& serial, uint16_t dataLen);
        WTSerialStreamer(const WTSerialStreamer&)            = delete;
        WTSerialStreamer& operator=(const WTSerialStreamer&) = delete;
        WTSerialStreamer(WTSerialStreamer&&)                 = delete;
        WTSerialStreamer& operator=(WTSerialStreamer&&)      = delete;

        WTSerial& serial_;
        uint8_t checksum_;
        bool ended_;
        bool aborted_;
    };

    /**
     * @brief 创建流式发送器
     * @param dataLen 数据区长度（不包括起始字节、长度字段、校验和、结束字节）
     * @return WTSerialStreamer* 流式发送器指针（需手动调用 delete 或使用 unique_ptr）
     */
    WTSerialStreamer* stream(uint16_t dataLen);

  private:
    /**
     * @brief 计算校验和
     * @param data 数据缓冲区
     * @param len 数据长度
     * @return uint8_t 校验和
     */
    uint8_t calculateChecksum(uint8_t* data, uint16_t len);

    /**
     * @brief 发送完整的帧（包括起始字节、长度、数据、校验、结束字节）
     * @param data 数据缓冲区
     * @param len 数据长度
     */
    void sendFrame(uint8_t* data, uint16_t len);

  public:
    /**
     * @brief 设置接收超时时间
     * @param timeout 超时时间（毫秒）
     */
    void setReceiveTimeout(unsigned long timeout);

    /**
     * @brief 暴露原始串口写入能力（供子类绕过基类帧封装使用）
     *
     * 主要用于实现非 WTSerial 标准帧格式的协议（如纯文本 AT 指令），
     * 子类可直接写入原始字节流，不经过 0x7E/长度/校验/0xEF 帧封装。
     */
    void rawWrite(uint8_t data);
    void rawWrite(const uint8_t* data, size_t len);

    /**
     * @brief 暴露原始串口读取能力（供子类绕开发送帧写入后的回读使用）
     */
    int rawRead();

    /**
     * @brief 检查串口是否有可读数据
     */
    bool rawAvailable();

    /**
     * @brief 获取当前时间戳（毫秒）
     */
    unsigned long rawMillis();

    /**
     * @brief 获取长度字段字节数配置
     * @return WTSerialLenByteLen 长度字段字节数
     */
    WTSerialLenByteLen getLenByteLen() const { return lenByteLen_; }

    /**
     * @brief 获取校验方式配置
     * @return WTSerialVerify 校验方式
     */
    WTSerialVerify getVerify() const { return verify_; }

  private:
    SerialInterface& serial_;       // 通信接口实例
    WTSerialLenByteLen lenByteLen_; // 长度字段字节数
    WTSerialVerify verify_;         // 校验方式
    WTSerialState state_;           // 接收状态机状态
    uint16_t dataLen_;              // 当前接收到的数据长度
    uint16_t frameLen_;             // 当前帧期望长度（接收状态机使用）
    uint8_t lenHigh_;               // 2 字节长度字段的高字节暂存
    uint32_t checksum_;             // 校验值
    unsigned long lastReceiveTime_; // 上次接收字节的时间
    unsigned long receiveTimeout_;  // 接收超时时间（毫秒）
};

#endif
