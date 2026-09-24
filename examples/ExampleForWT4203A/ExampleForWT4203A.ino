/**
 * @brief WT4203A-C02 TOF 传感模组使用示例
 * 展示实时距离查询、参数配置与 OUT 触发脚读取
 *
 * 接线（模组 -> Arduino）：
 *   VCC -> 3.3V（严禁接 5V，绝对最大额定 3.5V）
 *   GND -> GND
 *   TX  -> D3（软件串口 RX）
 *   RX  -> D4（软件串口 TX）
 *   OUT -> D2（可选，触发状态硬件输出）
 */
#include <Arduino.h>
#include "WTSerial.h"
#include "WT4203A.h"

// 示例1: 使用软件串口（推荐，避免与 Serial 打印冲突）
#define SOFT_SERIAL_RX 3
#define SOFT_SERIAL_TX 4
SoftwareSerialAdapter softwareSerialAdapter(SOFT_SERIAL_RX, SOFT_SERIAL_TX);
WT4203A tof(softwareSerialAdapter);

// 示例2: 使用硬件串口（与 Serial 打印冲突，需换用 Serial1 等多余串口的板卡）
//HardwareSerialAdapter hardwareSerialAdapter(Serial1);
//WT4203A tof(hardwareSerialAdapter);

// OUT 触发脚接 MCU 引脚（可选）
#define TOF_OUT_PIN 2

void setup() {
    Serial.begin(9600);

    // 模组默认 9600 波特率，8N1
    tof.begin(9600);

    Serial.println("WT4203A-C02 TOF Module Initialized");

    // 查询模块信息，期望输出 "WT4203A_C02"
    char info[16];
    if (tof.queryModuleInfo(info, sizeof(info))) {
        Serial.print("Module Info: ");
        Serial.println(info);
    } else {
        Serial.println("Module Info query failed");
    }

    // 查询工程编号，期望输出 "WTU260518-1E0-S-RD01V1.00"
    char projectId[32];
    if (tof.queryProjectId(projectId, sizeof(projectId))) {
        Serial.print("Project ID: ");
        Serial.println(projectId);
    }

    // 参数配置（设置类指令均带断电记忆）
    tof.setTriggerDistance(300);              // 触发亮灯距离 300mm（默认 300mm）
    tof.setTriggerLevel(TOF_LEVEL_HIGH);      // 进入触发距离 OUT 输出高电平（默认）
    tof.setWorkMode(TOF_WORK_HIGH_SPEED);     // 高速模式（默认）
    tof.setLpInterval(TOF_LP_1000MS);         // 低功耗检测间隔 1000ms（默认）

    // 串扰标定：盖板装配完成后执行一次即可（带断电记忆）
    // tof.crosstalkCalibrate();

    // 绑定 OUT 触发脚（可选）
    tof.beginTriggerOut(TOF_OUT_PIN);
}

void loop() {
    // 查询实时检测距离
    int16_t dist = tof.queryDistance();
    if (dist >= 0) {
        Serial.print("Distance: ");
        Serial.print(dist);
        Serial.println(" mm");
    } else {
        Serial.println("Distance query failed");
    }

    // OUT 触发脚状态：进入触发距离时为设定电平（默认高）
    Serial.print("Trigger OUT: ");
    Serial.println(tof.readTriggerOut() ? "HIGH (in range)" : "LOW (out of range)");

    delay(500);
}
