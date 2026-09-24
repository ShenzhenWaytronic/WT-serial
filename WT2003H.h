#ifndef WT2003H_h
#define WT2003H_h

#include "WTSerial.h"

#ifdef ARDUINO
#include <Arduino.h> // 在Arduino环境下需要String类
#endif

typedef enum
{
    WT2003H_NONE      = 0,
    WT2003H_IDX_PLAY  = 0xA0,
    WT2003H_NAME_PLAY = 0xA1,
    WT2003H_PAUSE     = 0xAA,
    WT2003H_STOP      = 0xAB,
    WT2003H_NEXT      = 0xAC,
    WT2003H_PREV      = 0xAD,
    WT2003H_VOLSET    = 0xAE,
    WT2003H_PLAYMODE  = 0xAF,
    WT2003H_SPKCHANEL = 0xB6,
} WT2003H_CMD;

// 循环模式
#define MP3_LOOP_NONE   0 // 单曲不循环播放模式
#define MP3_LOOP_ONE    1 // 文件夹循环播放模式
#define MP3_LOOP_ALL    2 // 所有曲目循环播放模式
#define MP3_LOOP_RANDOM 3 // 随机播放模式

#define MP3_STATUS_STOPPED 0
#define MP3_STATUS_PLAYING 1
#define MP3_STATUS_PAUSED  2
#define MP3_STATUS_FF      3
#define MP3_STATUS_FR      4

// 输出模式定义
#define MP3_MODE_PWM 0x00 // PWM输出模式
#define MP3_MODE_DAC 0x01 // DAC输出模式

/**
 * @brief WT2003H MP3模块类
 * 重构版本：只支持通过 SerialInterface 接口使用，不再直接支持引脚参数
 */
class WT2003H : public WTSerial
{
  public:
    /**
     * @brief 构造函数 - 使用自定义 SerialInterface
     * @param serial SerialInterface 实例
     */
    explicit WT2003H(SerialInterface& serial) : WTSerial(serial)
    {
        setFrameFormat(WT_SERIAL_LEN_1BYTE, WT_SERIAL_VERIFY_SUM);
    }

    // 播放控制方法
    void pause();
    void stop();
    void next();
    void prev();

    // 音量控制方法
    void setVolume(byte volumeFrom0To30);

    // 文件播放方法
    void playFileByIndexNumber(unsigned int fileNumber);
    void playFileName(String fileName);

    // 循环模式设置方法
    void setLoopMode(byte loopMode);

    /** 设置输出模式
     * 在 WT2003H4-M09 模块，仅支持 SPK 模式
     * @param mode 0x00: SPK模式 (喇叭输出), 0x01: DAC模式 (音频输出)
     */
    void setMode(byte mode);

  protected:
    
};

#endif
