/**
 * @brief WT2003H 新版本API使用示例
 * 展示如何使用硬件串口、软件串口和自定义串口
 */
#include <Arduino.h>
#include "WTSerial.h"
#include "WT2003H.h"

// 示例1: 使用默认硬件串口（根据不同板卡可能是Serial或Serial1）
//HardwareSerialAdapter hardwareSerialAdapter(Serial); // 大多数板卡默认使用Serial
//WT2003H wt2003h_handle(hardwareSerialAdapter);

// 示例2: 使用软件串口（需要定义引脚）
#define SOFT_SERIAL_RX 3
#define SOFT_SERIAL_TX 4
SoftwareSerialAdapter softwareSerialAdapter(SOFT_SERIAL_RX, SOFT_SERIAL_TX);
WT2003H wt2003h_handle(softwareSerialAdapter);

void setup() {
    Serial.begin(9600);
    
    // 示例1: 使用硬件串口初始化WT2003H 这个跟Arduino的串口打印会有冲突
    // wt2003h_hardware.begin(115200);
    
    // 示例2: 使用软件串口初始化WT2003H
    wt2003h_handle.begin(115200);
    
    Serial.println("WT2003H MP3 Module Initialized");
    
    // 设置音量
    wt2003h_handle.setVolume(20);
    
    // 设置输出模式为PWM模式(默认也是PWM模式，这里只是示例)，WT2003H支持PWM和DAC两种输出模式，但M09模块只支持PWM模式
    wt2003h_handle.setMode(MP3_MODE_PWM);
    
    // 设置循环模式(这里设置为单曲不循环播放模式，默认是单曲不循环播放模式)
    wt2003h_handle.setLoopMode(MP3_LOOP_NONE);
    
    wt2003h_handle.next();

    // // 播放索引为1的文件
    // wt2003h_handle.playFileByIndexNumber(1);
    
    // 播放指定文件名的文件
    // wt2003h_handle.playFileName("TEST.MP3");
}

void loop() {
    // 每隔5秒切换到下一首
    wt2003h_handle.next();
    delay(10000);
}
