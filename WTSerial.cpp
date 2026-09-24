/**
 * @file WTSerial.cpp
 * @author Zhou Gang (835825500@qq.com)
 * @brief WT 串口通信库 实现
 * @version 0.2
 * @date 2025-12-05
 * @copyright Copyright (c) 2025 Waytronic Technology Co., Ltd.
 */
#include "WTSerial.h"

#ifndef ARDUINO
#include <string.h>
#endif

// ****************************************
// 构造函数与初始化
// ****************************************

WTSerial::WTSerial(SerialInterface& serial)
    : serial_(serial),
      lenByteLen_(WT_SERIAL_LEN_1BYTE),
      verify_(WT_SERIAL_VERIFY_SUM),
      state_(WT_SERIAL_STATE_WAIT_START),
      dataLen_(0),
      frameLen_(0),
      lenHigh_(0),
      checksum_(0),
      lastReceiveTime_(0),
      receiveTimeout_(100) {  // 默认接收超时时间100ms
}

// 设置接收超时时间
void WTSerial::setReceiveTimeout(unsigned long timeout) {
    receiveTimeout_ = timeout;
}

void WTSerial::rawWrite(uint8_t data) {
    serial_.write(data);
}

void WTSerial::rawWrite(const uint8_t* data, size_t len) {
    serial_.write(const_cast<uint8_t*>(data), len);
}

int WTSerial::rawRead() {
    return serial_.read();
}

bool WTSerial::rawAvailable() {
    return serial_.available();
}

unsigned long WTSerial::rawMillis() {
    return serial_.millis();
}

bool WTSerial::begin(long baudRate) {
    return serial_.begin(baudRate);
}

void WTSerial::setFrameFormat(WTSerialLenByteLen lenByteLen, WTSerialVerify verify) {
    lenByteLen_ = lenByteLen;
    verify_ = verify;
}

uint8_t WTSerial::calculateChecksum(uint8_t* data, uint16_t len) {
    uint8_t sum = 0;
    for (uint16_t i = 0; i < len; i++) {
        sum += data[i];
    }
    return sum;
}

// ****************************************
// 私有辅助函数
// ****************************************


// ****************************************
// 通信模式2: 阻塞等待确认（回调函数版本）
// ****************************************

bool WTSerial::sendWithAck(uint8_t* data, uint16_t len,
                          AckVerifyCallback ackVerify,
                          unsigned long timeout) {
    // 清理接收缓冲区
    while (serial_.available()) {
        serial_.read();
    }

    // 发送数据
    sendFrame(data, len);

    // 设置超时时间
    unsigned long startTime = serial_.millis();

    // 等待确认
    uint8_t receivedBuffer[256];
    uint16_t receivedLen = 0;

    while (serial_.millis() - startTime < timeout) {
        if (serial_.available()) {
            int byte = serial_.read();
            if (byte != -1) {
                if (receivedLen < 255) { // 留一个字节的安全空间
                    receivedBuffer[receivedLen++] = (uint8_t)byte;

                    // 使用回调函数验证收到的数据
                    if (ackVerify(receivedBuffer, receivedLen)) {
                        // 确认包符合预期
                        return true;
                    }
                } else {
                    // 缓冲区即将溢出，重置
                    receivedLen = 0;
                }
            }
        }
    }

    // 超时
    return false;
}

// ****************************************
// 通信模式3: 带重发机制的可靠通信（回调函数版本）
// ****************************************

bool WTSerial::sendWithRetry(uint8_t* data, uint16_t len,
                           AckVerifyCallback ackVerify,
                           int maxRetries, unsigned long retryInterval,
                           unsigned long timeout) {
    for (int retry = 0; retry <= maxRetries; retry++) {
        // 尝试发送并等待确认
        if (sendWithAck(data, len, ackVerify, timeout)) {
            return true;
        }

        // 如果不是最后一次重试，等待重试间隔
        if (retry < maxRetries) {
            unsigned long startTime = serial_.millis();
            while (serial_.millis() - startTime < retryInterval) {
                // 等待
            }
        }
    }

    // 所有重试都失败
    return false;
}

void WTSerial::sendFrame(uint8_t* data, uint16_t len)
{
    uint8_t sum = 0;

    // 发送起始字节
    serial_.write(WT_SERIAL_START_BYTE);

    // 发送长度字段
    if (lenByteLen_ == WT_SERIAL_LEN_1BYTE)
    {
        uint8_t frameLen = (len + 2) & 0xFF; // 数据长度 + 校验 + 结束字节
        serial_.write(frameLen);

        if (verify_ == WT_SERIAL_VERIFY_SUM)
        {
            sum += frameLen;
        }
    }
    else if (lenByteLen_ == WT_SERIAL_LEN_2BYTE)
    {
        uint16_t frameLen = (len + 3) & 0xFFFF; // 数据长度 + 校验 + 结束字节 + 长度高字节
        serial_.write((frameLen >> 8) & 0xFF);
        serial_.write(frameLen & 0xFF);

        if (verify_ == WT_SERIAL_VERIFY_SUM)
        {
            sum += (frameLen >> 8) & 0xFF;
            sum += frameLen & 0xFF;
        }
    }

    // 发送数据
    serial_.write(data, len);

    // 计算并发送校验
    if (verify_ == WT_SERIAL_VERIFY_SUM)
    {
        sum += calculateChecksum(data, len);
        serial_.write(sum);
    }
    else if (verify_ == WT_SERIAL_VERIFY_CRC32)
    {
        // TODO: 实现 CRC32 校验
        // 暂时不发送校验
    }

    // 发送结束字节
    serial_.write(WT_SERIAL_END_BYTE);
}

// ****************************************
// 通信模式1: 只发不收
// ****************************************

void WTSerial::send(uint8_t* data, uint16_t len) { sendFrame(data, len); }

// ****************************************
// 通信模式2: 阻塞等待确认
// ****************************************

bool WTSerial::sendWithAck(uint8_t* data,
                           uint16_t len,
                           uint8_t* expectedAck,
                           uint16_t ackLen,
                           unsigned long timeout)
{
    // 清理接收缓冲区
    while (serial_.available())
    {
        serial_.read();
    }

    // 发送数据
    sendFrame(data, len);

    // 设置超时时间
    unsigned long startTime = serial_.millis();

    // 等待确认
    uint16_t receivedLen = 0;
    uint8_t receivedBuffer[256];

    while (serial_.millis() - startTime < timeout)
    {
        if (serial_.available())
        {
            int byte = serial_.read();
            if (byte != -1)
            {
                if (receivedLen < 256)
                {
                    receivedBuffer[receivedLen++] = (uint8_t)byte;

                    // 检查是否已经接收到足够长度的数据
                    if (receivedLen == ackLen)
                    {
                        // 比较接收到的数据与预期的确认包
                        bool match = true;
                        for (uint16_t i = 0; i < ackLen; i++)
                        {
                            if (receivedBuffer[i] != expectedAck[i])
                            {
                                match = false;
                                break;
                            }
                        }

                        if (match)
                        {
                            // 收到正确的确认
                            return true;
                        }

                        // 不是预期的确认，继续接收
                        receivedLen = 0;
                    }
                }
                else
                {
                    // 缓冲区溢出，重置
                    receivedLen = 0;
                }
            }
        }
    }

    // 超时
    return false;
}

// ****************************************
// 通信模式3: 带重发机制的可靠通信
// ****************************************

bool WTSerial::sendWithRetry(uint8_t* data,
                             uint16_t len,
                             uint8_t* expectedAck,
                             uint16_t ackLen,
                             int maxRetries,
                             unsigned long retryInterval,
                             unsigned long timeout)
{
    for (int retry = 0; retry <= maxRetries; retry++)
    {
        // 尝试发送并等待确认
        if (sendWithAck(data, len, expectedAck, ackLen, timeout))
        {
            return true;
        }

        // 如果不是最后一次重试，等待重试间隔
        if (retry < maxRetries)
        {
            unsigned long startTime = serial_.millis();
            while (serial_.millis() - startTime < retryInterval)
            {
                // 等待
            }
        }
    }

    // 所有重试都失败
    return false;
}

// ****************************************
// 接收功能
// ****************************************

bool WTSerial::receive(uint8_t* buffer, uint16_t bufferSize, uint16_t& actualLen)
{
    while (serial_.available())
    {
        // 检查接收超时：如果不是在等待起始字节状态，并且超过超时时间没有收到新字节
        if (state_ != WT_SERIAL_STATE_WAIT_START) {
            unsigned long currentTime = serial_.millis();
            if (currentTime - lastReceiveTime_ > receiveTimeout_) {
                // 超时，重置状态机到初始状态
                dataLen_ = 0;
                checksum_ = 0;
                frameLen_ = 0;
                state_ = WT_SERIAL_STATE_WAIT_START;
            }
        }

        int byte = serial_.read();
        if (byte == -1)
        {
            continue;
        }

        uint8_t currentByte = (uint8_t)byte;

        // 更新上次接收字节的时间
        lastReceiveTime_ = serial_.millis();

        switch (state_)
        {
            case WT_SERIAL_STATE_WAIT_START:
                if (currentByte == WT_SERIAL_START_BYTE)
                {
                    dataLen_ = 0;
                    checksum_ = 0;
                    frameLen_ = 0;
                    state_ = WT_SERIAL_STATE_READ_LEN;
                }
                break;

            case WT_SERIAL_STATE_READ_LEN:
                if (lenByteLen_ == WT_SERIAL_LEN_1BYTE)
                {
                    frameLen_ = currentByte;
                    if (verify_ == WT_SERIAL_VERIFY_SUM)
                    {
                        checksum_ += currentByte;
                    }
                    state_ = WT_SERIAL_STATE_READ_DATA;
                }
                else if (lenByteLen_ == WT_SERIAL_LEN_2BYTE)
                {
                    if (dataLen_ == 0)
                    {
                        lenHigh_ = currentByte;
                        dataLen_ = 1;
                    }
                    else
                    {
                        frameLen_ = (lenHigh_ << 8) | currentByte;
                        if (verify_ == WT_SERIAL_VERIFY_SUM)
                        {
                            checksum_ += lenHigh_;
                            checksum_ += currentByte;
                        }
                        dataLen_ = 0;
                        state_ = WT_SERIAL_STATE_READ_DATA;
                    }
                }
                break;

            case WT_SERIAL_STATE_READ_DATA:
                if (dataLen_ < bufferSize - 1)
                { // 留一个字节给校验
                    buffer[dataLen_] = currentByte;

                    if (verify_ == WT_SERIAL_VERIFY_SUM)
                    {
                        checksum_ += currentByte;
                    }

                    dataLen_++;

                    // 检查是否已经读取了所有数据
                    if (lenByteLen_ == WT_SERIAL_LEN_1BYTE)
                    {
                        // LEN_1BYTE: frameLen = 数据长度 + 校验 + 结束字节
                        if (dataLen_ >= (frameLen_ - 2))
                        {
                            state_ = WT_SERIAL_STATE_VERIFY;
                        }
                    }
                    else if (lenByteLen_ == WT_SERIAL_LEN_2BYTE)
                    {
                        // LEN_2BYTE: frameLen = 数据长度 + 校验 + 结束字节 + 长度高字节
                        if (dataLen_ >= (frameLen_ - 3))
                        {
                            state_ = WT_SERIAL_STATE_VERIFY;
                        }
                    }
                }
                else
                {
                    // 缓冲区溢出，重置状态机
                    state_ = WT_SERIAL_STATE_WAIT_START;
                }
                break;

            case WT_SERIAL_STATE_VERIFY:
                if (verify_ == WT_SERIAL_VERIFY_SUM)
                {
                    if ((uint8_t)checksum_ == currentByte)
                    {
                        // 校验成功，等待结束字节
                        state_ = WT_SERIAL_STATE_COMPLETE;
                    }
                    else
                    {
                        // 校验失败
                        state_ = WT_SERIAL_STATE_WAIT_START;
                    }
                }
                else if (verify_ == WT_SERIAL_VERIFY_CRC32)
                {
                    // TODO: 实现 CRC32 校验
                    // 暂时直接跳过
                    state_ = WT_SERIAL_STATE_COMPLETE;
                }
                break;

            case WT_SERIAL_STATE_COMPLETE:
                if (currentByte == WT_SERIAL_END_BYTE)
                {
                    // 接收到完整的帧
                    actualLen = dataLen_;
                    state_ = WT_SERIAL_STATE_WAIT_START;
                    return true;
                }
                // 结束字节错误，重置
                state_ = WT_SERIAL_STATE_WAIT_START;
                break;
        }
    }

    // 未接收到完整的帧
    actualLen = 0;
    return false;
}

// ****************************************
// 流式发送功能
// ****************************************

WTSerial::WTSerialStreamer::WTSerialStreamer(WTSerial& serial, uint16_t dataLen)
    : serial_(serial), checksum_(0), ended_(false), aborted_(false)
{
    SerialInterface& s = serial_.serial_;

    // 发送起始字节和长度字段
    s.write(WT_SERIAL_START_BYTE);

    if (serial_.getLenByteLen() == WT_SERIAL_LEN_1BYTE)
    {
        uint8_t frameLen = (dataLen + 2) & 0xFF; // 数据长度 + 校验 + 结束字节
        s.write(frameLen);
        if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
        {
            checksum_ += frameLen;
        }
    }
    else if (serial_.getLenByteLen() == WT_SERIAL_LEN_2BYTE)
    {
        uint16_t frameLen = (dataLen + 3) & 0xFFFF; // 数据长度 + 校验 + 结束字节 + 长度高字节
        s.write((frameLen >> 8) & 0xFF);
        s.write(frameLen & 0xFF);
        if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
        {
            checksum_ += (frameLen >> 8) & 0xFF;
            checksum_ += frameLen & 0xFF;
        }
    }
}

void WTSerial::WTSerialStreamer::write(uint8_t data)
{
    if (ended_ || aborted_) { return; }
    serial_.serial_.write(data);
    if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
    {
        checksum_ += data;
    }
}

void WTSerial::WTSerialStreamer::write(const uint8_t* data, size_t len)
{
    if (ended_ || aborted_) { return; }
    serial_.serial_.write(const_cast<uint8_t*>(data), len);
    if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
    {
        for (size_t i = 0; i < len; i++)
        {
            checksum_ += data[i];
        }
    }
}

void WTSerial::WTSerialStreamer::write_P(const char* data, size_t len)
{
    if (ended_ || aborted_) { return; }

    // 使用栈 buffer 分块发送 Flash 数据
    uint8_t buffer[32];
    size_t remaining = len;

    while (remaining > 0)
    {
        size_t chunkSize = (remaining < sizeof(buffer)) ? remaining : sizeof(buffer);
    #ifdef ARDUINO
        memcpy_P(buffer, data, chunkSize);
    #else
        memcpy(buffer, data, chunkSize);
    #endif
        serial_.serial_.write(buffer, chunkSize);

        if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
        {
            for (size_t i = 0; i < chunkSize; i++)
            {
                checksum_ += buffer[i];
            }
        }

        data += chunkSize;
        remaining -= chunkSize;
    }
}

void WTSerial::WTSerialStreamer::end()
{
    if (ended_ || aborted_) { return; }
    ended_ = true;

    // 发送校验和
    if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
    {
        serial_.serial_.write(checksum_);
    }
    else if (serial_.getVerify() == WT_SERIAL_VERIFY_CRC32)
    {
        // TODO: 实现 CRC32 校验
    }

    // 发送结束字节
    serial_.serial_.write(WT_SERIAL_END_BYTE);
}

void WTSerial::WTSerialStreamer::abort()
{
    if (ended_) { return; }
    aborted_ = true;
}

WTSerial::WTSerialStreamer* WTSerial::stream(uint16_t dataLen)
{
    return new WTSerialStreamer(*this, dataLen);
}
