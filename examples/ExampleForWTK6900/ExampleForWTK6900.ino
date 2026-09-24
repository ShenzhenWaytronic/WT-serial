/**
 * @brief WTK6900 语音识别芯片示例
 * 展示语音识别结果接收和主动播报功能
 * 自动生成 by wtk6900_parser.py (共 12 条词条)
 */
#include <Arduino.h>
#include "WTSerial.h"
#include "WTK6900Local.h"

// 使用软件串口（需要定义引脚）
#define SOFT_SERIAL_RX 3
#define SOFT_SERIAL_TX 4
SoftwareSerialAdapter softwareSerialAdapter(SOFT_SERIAL_RX, SOFT_SERIAL_TX);
WTK6900Local wtk6900_handle(softwareSerialAdapter);

void setup() {
    Serial.begin(115200);

    // 初始化 WTK6900（默认波特率 9600）
    wtk6900_handle.begin(9600);

    Serial.println("WTK6900 语音识别模块初始化成功");
}

void loop() {
    // 检查是否有语音识别结果
    if (wtk6900_handle.available()) {
        WTK6900_CmdIndex cmd = wtk6900_handle.getResult();

        // 打印识别结果
        Serial.print("识别到命令: ");
        Serial.println(wtk6900_handle.getCmdName(cmd));

        // 根据不同命令执行相应操作
        switch (cmd) {
            case WTK6900_CMD_0:  // 上电播放
                Serial.println("> 上电播放");
                break;
            case WTK6900_CMD_1:  // 退出唤醒
                Serial.println("> 退出唤醒");
                break;
            case WTK6900_CMD_2:  // 小蜂管家
                Serial.println("> 小蜂管家");
                break;
            case WTK6900_CMD_3:  // 打开灯光
                Serial.println("> 打开灯光");
                break;
            case WTK6900_CMD_4:  // 关闭灯光
                Serial.println("> 关闭灯光");
                break;
            case WTK6900_CMD_5:  // 调亮灯光
                Serial.println("> 调亮灯光");
                break;
            case WTK6900_CMD_6:  // 调暗灯光
                Serial.println("> 调暗灯光");
                break;
            case WTK6900_CMD_7:  // 调到黄光
                Serial.println("> 调到黄光");
                break;
            case WTK6900_CMD_8:  // 调到白光
                Serial.println("> 调到白光");
                break;
            case WTK6900_CMD_9:  // 调到自然光
                Serial.println("> 调到自然光");
                break;
            case WTK6900_CMD_10:  // 音量增大
                Serial.println("> 音量增大");
                break;
            case WTK6900_CMD_11:  // 音量减小
                Serial.println("> 音量减小");
                break;
        }
    }
}

// ==================== 辅助函数 ====================

/**
 * @brief 主动播报指定内容
 * @param cmdIndex 命令词索引
 */
void speakCommand(WTK6900_CmdIndex cmdIndex) {
    wtk6900_handle.speak(cmdIndex);
}

/**
 * @brief 获取命令词名称
 * @param cmdIndex 命令词索引
 * @return 命令词名称字符串
 */
const char* getCommandName(WTK6900_CmdIndex cmdIndex) {
    return wtk6900_handle.getCmdName(cmdIndex);
}