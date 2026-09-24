/**
 * @file WT3000T.cpp
 * @author Zhou Gang (835825500@qq.com)
 * @brief 3000T TTS 支持方法
 * @version 0.2
 * @date 2025-12-05
 * @copyright Copyright (c) 2025 Waytronic Technology Co., Ltd.
 */

/******************************************************
 * @brief 3000T TTS 支持接口
 * WT3000T_TTS_Trans 发送TTS文本
 * WT3000T_TTS_SetCoder 设置编码格式
 * WT3000T_TTS_SetVolume 设置音量
 ******************************************************/
#include "WT3000T.h"

#ifdef ARDUINO
#include <Arduino.h>
#endif

// 实现 WT3000T 类的成员函数

void WT3000T::WT3000T_TTS_Trans(String ttsData)
{
    size_t dataLen = ttsData.length();
    if (dataLen == 0) { return; }
    WT3000T_SendTtsData(ttsData.c_str(), dataLen, false);
}

#ifdef ARDUINO
void WT3000T::WT3000T_TTS_Trans(const __FlashStringHelper* ttsDataFlash)
{
    size_t dataLen = strlen_P(reinterpret_cast<const char*>(ttsDataFlash));
    if (dataLen == 0) { return; }
    WT3000T_SendTtsData(reinterpret_cast<const char*>(ttsDataFlash), dataLen, true);
}
#endif

void WT3000T::WT3000T_SendTtsData(const char* data, size_t dataLen, bool isFlash)
{
    // 计算包数（每包最多 255 字节数据）
    uint16_t packetCount = (dataLen + 254) / 255;

    // 计算帧数据区总长度
    // 数据区 = 3(模块包头) + (3(每包开销: 0x03 0xE8 长度) + 数据) * 包数
    //       = dataLen + 3 * packetCount + 3
    uint16_t frameDataLen = dataLen + 3 * packetCount + 3;

    // 使用流式发送器
    WTSerial::WTSerialStreamer* streamer = stream(frameDataLen);
    if (streamer == nullptr) { return; }

    // 发送模块包头 0x01, 0x00, 0x03
    uint8_t moduleHeader[] = {0x01, 0x00, 0x03};
    streamer->write(moduleHeader, sizeof(moduleHeader));

    // 分包发送 TTS 数据
    const char* flashPtr = data;
    const char* ramPtr = data;
    size_t remaining = dataLen;

    while (remaining > 0)
    {
        uint8_t chunkSize = (remaining > 255) ? 255 : remaining;

        // 发送 TTS 包头：0x03 0xE8 数据长度
        uint8_t ttsHeader[] = {0x03, 0xE8, chunkSize};
        streamer->write(ttsHeader, sizeof(ttsHeader));

        // 发送数据
        if (isFlash)
        {
            streamer->write_P(flashPtr, chunkSize);
            flashPtr += chunkSize;
        }
        else
        {
            streamer->write(reinterpret_cast<const uint8_t*>(ramPtr), chunkSize);
            ramPtr += chunkSize;
        }

        remaining -= chunkSize;
    }

    // 自动计算校验和、发送校验和和结束字节
    streamer->end();
    delete streamer;

    delay(20);
}

void WT3000T::WT3000T_TTS_SetCoder(WT3000T_CODER coder)
{
    uint8_t sendData[7] = {0x03, 0xEF, 0x01, 0x06};
    sendData[3]         = coder;
    WT3000T_Send(sendData, sizeof(sendData));
    delay(20);
}

void WT3000T::WT3000T_TTS_SetVolume(uint8_t vol)
{
    uint8_t sendData[4] = {0x00, 0xCC, 0x01, 0x01};
    sendData[3]         = vol;
    WT3000T_Send(sendData, sizeof(sendData));
    delay(20);
}

void WT3000T::WT3000T_Send(uint8_t* data, uint16_t len)
{
    const uint8_t PACKET_HEADER[]   = {0x01, 0x00, 0x03}; // 流水号 + 应答标志 + 数据帧来源
    const size_t PACKET_HEADER_SIZE = sizeof(PACKET_HEADER);

    // 使用流式发送器
    WTSerial::WTSerialStreamer* streamer = stream(len + PACKET_HEADER_SIZE);
    if (streamer == nullptr) { return; }

    streamer->write(PACKET_HEADER, PACKET_HEADER_SIZE);
    streamer->write(data, len);
    streamer->end();
    delete streamer;

    delay(20);
}