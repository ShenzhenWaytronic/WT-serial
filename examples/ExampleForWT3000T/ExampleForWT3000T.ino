/**
 * @brief WTSerial 新版本API使用示例
 * 展示如何使用硬件串口、软件串口和自定义串口
 */
#include <Arduino.h>
#include "WTSerial.h"
#include "WT3000T.h"

// 示例1: 使用默认硬件串口（根据不同板卡可能是Serial或Serial1、Serial2等等）
// HardwareSerialAdapter hardwareSerialAdapter(Serial);
// WT3000T wt3000t_handle(hardwareSerialAdapter);

// 示例2: 使用软件串口（需要定义引脚）
#define SOFT_SERIAL_RX 3
#define SOFT_SERIAL_TX 4
SoftwareSerialAdapter softwareSerialAdapter(SOFT_SERIAL_RX, SOFT_SERIAL_TX);
WT3000T wt3000t_handle(softwareSerialAdapter);

void setup() {
    // 硬件串口初始化 跟硬件串口冲突
    Serial.begin(9600);
    
    // 初始化
     wt3000t_handle.begin(9600);
     wt3000t_handle.WT3000T_TTS_SetCoder(WT3000T_TTS_UTF8);
     wt3000t_handle.WT3000T_TTS_SetVolume(30);
    
    delay(500);

    // 发送测试文本 跟硬件串口冲突
    Serial.println("WT3000T TTS Module Initialized");
    
    // 串口发送
    // wt3000t_handle.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _SPEED_5_ + _TONE_5_ + 
    //      "你好, 欢迎使用唯创知音WT3000T语音合成模块");
    wt3000t_handle.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _SPEED_5_ + _TONE_5_);
    // 使用 Arduino 特性 F 宏, 使文字存在Flash, 降低 RAM 的使用
    wt3000t_handle.WT3000T_TTS_Trans(F("你好, 欢迎使用唯创知音WT3000T语音合成模块"));
}

void loop() {
}
