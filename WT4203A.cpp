/**
 * @file WT4203A.cpp
 * @author Zhou Gang (835825500@qq.com)
 * @brief WT4203A-C02 dToF 测距传感模组驱动实现
 * @version 0.1
 * @date 2026-09-03
 * @copyright Copyright (c) 2026 Waytronic Technology Co., Ltd.
 */
#include "WT4203A.h"

// ****************************************
// 协议常量
// ****************************************

// 传感指令（固定，见说明书 2.2 指令格式）
static const uint8_t kSensorHeader[2] = {0xFF, 0x0B};

// transact 内部接收缓冲大小
// （最长应答：查询工程编号 CB 帧总长 31 字节，数据区 28 字节，64 字节留足余量）
static const uint16_t kRxBufferSize = 64;

// 本驱动请求参数最长 2 字节（触发距离）
static const uint8_t kMaxParamLen = 2;

// OUT 引脚未绑定标记
static const uint8_t kOutPinUnbound = 255;

// ****************************************
// 内部流程
// ****************************************

bool WT4203A::transact(uint8_t cmd, const uint8_t* params, uint8_t paramLen,
                       uint8_t* resp, uint8_t& respLen, unsigned long timeoutMs)
{
    respLen = 0;

    if (paramLen > kMaxParamLen || (paramLen > 0 && params == nullptr))
    {
        return false;
    }

    // 清空残留接收数据，避免上一条命令的迟到应答干扰本次解析
    while (rawAvailable())
    {
        rawRead();
    }

    // 组帧数据区：[FF 0B cmd params...]，由核心 sendFrame() 添加
    // 7E/长度/累加和/EF 封装（2 字节长度 + SUM 校验与说明书帧格式一致）
    uint8_t frame[3 + kMaxParamLen];
    frame[0] = kSensorHeader[0];
    frame[1] = kSensorHeader[1];
    frame[2] = cmd;
    for (uint8_t i = 0; i < paramLen; i++)
    {
        frame[3 + i] = params[i];
    }
    send(frame, (uint16_t)(3 + paramLen));

    // 轮询接收，直到收到合法应答或超时
    uint8_t rx[kRxBufferSize];
    uint16_t rxLen   = 0;
    unsigned long start = rawMillis();

    while (rawMillis() - start < timeoutMs)
    {
        if (!receive(rx, sizeof(rx), rxLen))
        {
            continue;
        }

        // 应答数据区最小长度：FF 0B cmd + 1 字节参数/状态 = 4
        if (rxLen < 4)
        {
            continue;
        }

        // 校验传感指令
        if (rx[0] != kSensorHeader[0] || rx[1] != kSensorHeader[1])
        {
            continue;
        }

        // 校验命令码（含 CB 应答为 CA 的固件特性）
        if (!isCmdMatch(cmd, rx[2]))
        {
            continue;
        }

        // 提取应答参数（不含 FF 0B 与命令码）
        uint8_t n = (uint8_t)(rxLen - 3);
        if (n > 0 && resp != nullptr)
        {
            for (uint8_t i = 0; i < n; i++)
            {
                resp[i] = rx[3 + i];
            }
        }
        respLen = n;
        return true;
    }

    return false;
}

bool WT4203A::isCmdMatch(uint8_t reqCmd, uint8_t respCmd)
{
    if (respCmd == reqCmd)
    {
        return true;
    }

    // 说明书 V1.02 示例：查询工程编号（CB）的应答命令字节为 CA，
    // 且其校验和按 CA 计算自洽（固件对两类信息查询均以 CA 应答）
    if (reqCmd == WT4203A_QUERY_PROJECT_ID && respCmd == WT4203A_QUERY_MODULE_INFO)
    {
        return true;
    }

    return false;
}

bool WT4203A::setCommand(uint8_t cmd, const uint8_t* params, uint8_t paramLen)
{
    uint8_t resp[8];
    uint8_t respLen = 0;

    // 设置类应答为 1 字节状态码，0x00=成功（说明书 V1.02 示例）
    if (!transact(cmd, params, paramLen, resp, respLen, responseTimeoutMs_))
    {
        return false;
    }
    return (respLen == 1 && resp[0] == 0x00);
}

bool WT4203A::queryString(uint8_t cmd, char* buf, uint8_t bufSize)
{
    if (buf == nullptr || bufSize < 2)
    {
        return false;
    }

    uint8_t resp[40]; // 最长字符串应答 25 字节（CB 工程编号）
    uint8_t respLen = 0;

    if (!transact(cmd, nullptr, 0, resp, respLen, responseTimeoutMs_))
    {
        return false;
    }

    // 缓冲区不足以容纳完整字符串（含 '\0'）时直接失败，不截断
    if (respLen == 0 || respLen > bufSize - 1)
    {
        return false;
    }

    for (uint8_t i = 0; i < respLen; i++)
    {
        buf[i] = (char)resp[i];
    }
    buf[respLen] = '\0';
    return true;
}

// ****************************************
// 配置指令
// ****************************************

bool WT4203A::setTriggerDistance(uint16_t mm)
{
    if (mm < TOF_TRIGGER_DIST_MIN_MM || mm > TOF_TRIGGER_DIST_MAX_MM)
    {
        return false;
    }

    uint8_t params[2] = {(uint8_t)(mm >> 8), (uint8_t)(mm & 0xFF)};
    return setCommand(WT4203A_SET_TRIGGER_DIST, params, 2);
}

bool WT4203A::setTriggerLevel(uint8_t level)
{
    if (level != TOF_LEVEL_LOW && level != TOF_LEVEL_HIGH)
    {
        return false;
    }
    return setCommand(WT4203A_SET_TRIGGER_LEVEL, &level, 1);
}

bool WT4203A::setWorkMode(uint8_t mode)
{
    if (mode != TOF_WORK_HIGH_SPEED && mode != TOF_WORK_LOW_POWER &&
        mode != TOF_WORK_DEEP_SLEEP)
    {
        return false;
    }
    return setCommand(WT4203A_SET_WORK_MODE, &mode, 1);
}

bool WT4203A::setLpInterval(uint8_t unit)
{
    if (unit < TOF_LP_250MS || unit > TOF_LP_1000MS)
    {
        return false;
    }
    return setCommand(WT4203A_SET_LP_INTERVAL, &unit, 1);
}

bool WT4203A::crosstalkCalibrate()
{
    return setCommand(WT4203A_CROSSTALK_CALIB, nullptr, 0);
}

// ****************************************
// 查询指令
// ****************************************

int16_t WT4203A::queryTriggerDistance()
{
    uint8_t resp[8];
    uint8_t respLen = 0;

    if (!transact(WT4203A_QUERY_TRIGGER_DIST, nullptr, 0, resp, respLen,
                  responseTimeoutMs_) ||
        respLen != 2)
    {
        return -1;
    }
    return (int16_t)(((uint16_t)resp[0] << 8) | resp[1]);
}

int8_t WT4203A::queryTriggerLevel()
{
    uint8_t resp[8];
    uint8_t respLen = 0;

    if (!transact(WT4203A_QUERY_TRIGGER_LEVEL, nullptr, 0, resp, respLen,
                  responseTimeoutMs_) ||
        respLen != 1)
    {
        return -1;
    }
    return (int8_t)resp[0];
}

int8_t WT4203A::queryWorkMode()
{
    uint8_t resp[8];
    uint8_t respLen = 0;

    if (!transact(WT4203A_QUERY_WORK_MODE, nullptr, 0, resp, respLen,
                  responseTimeoutMs_) ||
        respLen != 1)
    {
        return -1;
    }
    return (int8_t)resp[0];
}

int8_t WT4203A::queryLpInterval()
{
    uint8_t resp[8];
    uint8_t respLen = 0;

    if (!transact(WT4203A_QUERY_LP_INTERVAL, nullptr, 0, resp, respLen,
                  responseTimeoutMs_) ||
        respLen != 1)
    {
        return -1;
    }
    return (int8_t)resp[0];
}

int16_t WT4203A::queryDistance()
{
    uint8_t resp[8];
    uint8_t respLen = 0;

    if (!transact(WT4203A_QUERY_DISTANCE, nullptr, 0, resp, respLen,
                  responseTimeoutMs_) ||
        respLen != 2)
    {
        return -1;
    }
    return (int16_t)(((uint16_t)resp[0] << 8) | resp[1]);
}

bool WT4203A::queryModuleInfo(char* buf, uint8_t bufSize)
{
    return queryString(WT4203A_QUERY_MODULE_INFO, buf, bufSize);
}

bool WT4203A::queryProjectId(char* buf, uint8_t bufSize)
{
    return queryString(WT4203A_QUERY_PROJECT_ID, buf, bufSize);
}

// ****************************************
// OUT 触发脚辅助（仅 Arduino 环境）
// ****************************************

#ifdef ARDUINO

void WT4203A::beginTriggerOut(uint8_t pin)
{
    outPin_ = pin;
    pinMode(pin, INPUT);
}

bool WT4203A::readTriggerOut()
{
    if (outPin_ == kOutPinUnbound)
    {
        return false;
    }
    return digitalRead(outPin_) == HIGH;
}

#endif
