/**
 * @file WT3000T.h
 * @author Zhou Gang
 * @brief WT3000T TTS 支持
 * @version 0.1
 * @date 2025-12-03
 * @copyright Copyright (c) 2025 Waytronic
 */
#ifndef _WT3000T_h
#define _WT3000T_h

#ifdef ARDUINO
#include <Arduino.h> // 在Arduino环境下需要String类和Flash字符串支持
#endif

#include "WTSerial.h"

typedef enum
{
    WT3000T_TTS_UTF8 = 6,
    WT3000T_TTS_GBK = 2,
    WT3000T_TTS_ASCCI = 1,
} WT3000T_CODER;

#define _STREAMER_AIJIA_     String("[m3]")  // 艾佳（女声）
#define _STREAMER_AICHEN_    String("[m51]") // 艾诚（男声）
#define _STREAMER_AIDA_      String("[m52]") // 艾达（男声）
#define _STREAMER_AIQI_      String("[m53]") // 艾琪（女声）
#define _STREAMER_TANGLAOYA_ String("[m54]") // 唐老鸭（效果器）
#define _STREAMER_AITONG_    String("[m55]") // 艾彤（女童声）

#define _SPEED_0_  String("[s0]")
#define _SPEED_1_  String("[s1]")
#define _SPEED_2_  String("[s2]")
#define _SPEED_3_  String("[s3]")
#define _SPEED_4_  String("[s4]")
#define _SPEED_5_  String("[s5]")
#define _SPEED_6_  String("[s6]")
#define _SPEED_7_  String("[s7]")
#define _SPEED_8_  String("[s8]")
#define _SPEED_9_  String("[s9]")
#define _SPEED_10_ String("[s10]")

#define _TONE_0_  String("[t0]")
#define _TONE_1_  String("[t1]")
#define _TONE_2_  String("[t2]")
#define _TONE_3_  String("[t3]")
#define _TONE_4_  String("[t4]")
#define _TONE_5_  String("[t5]")
#define _TONE_6_  String("[t6]")
#define _TONE_7_  String("[t7]")
#define _TONE_8_  String("[t8]")
#define _TONE_9_  String("[t9]")
#define _TONE_10_ String("[t10]")

/**
 * @brief WT3000T 语音合成模块类
 * 重构版本：只支持通过 SerialInterface 接口使用，不再直接支持引脚参数
 */
class WT3000T : public WTSerial
{
  public:
    /**
     * @brief 构造函数 - 使用自定义 SerialInterface
     * @param serial SerialInterface 实例
     */
    explicit WT3000T(SerialInterface& serial) : WTSerial(serial), coder_(WT3000T_TTS_UTF8)
    {
        setFrameFormat(WT_SERIAL_LEN_2BYTE, WT_SERIAL_VERIFY_SUM);
    }

    /**
     * @brief 发送TTS文本进行语音合成（RAM 字符串版本）
     * @param ttsData 要合成的文本数据, 最长不超过2000字节，即中文字符1000字
     */
    void WT3000T_TTS_Trans(String ttsData);

    /**
     * @brief 发送TTS文本进行语音合成（Flash 字符串版本）
     * @param ttsDataFlash Flash 中的文本数据，节省 RAM
     */
    void WT3000T_TTS_Trans(const __FlashStringHelper* ttsDataFlash);

    /**
     * @brief 设置编码格式
     * @param coder 编码格式 WT3000T_CODER
     */
    void WT3000T_TTS_SetCoder(WT3000T_CODER coder);

    /**
     * @brief 设置音量
     * @param vol 音量值，范围0-30
     */
    void WT3000T_TTS_SetVolume(uint8_t vol);

  private:
    WT3000T_CODER coder_; // 编码格式
    void WT3000T_Send(uint8_t* data, uint16_t len);
    void WT3000T_SendTtsData(const char* data, size_t dataLen, bool isFlash);
};

#endif
