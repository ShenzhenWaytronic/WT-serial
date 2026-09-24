/**
 * @file WT4203A.h
 * @author Zhou Gang (835825500@qq.com)
 * @brief WT4203A-C02 dToF 测距传感模组驱动
 * @version 0.1
 * @date 2026-09-03
 * @copyright Copyright (c) 2026 Waytronic Technology Co., Ltd.
 *
 * 本驱动适配 WT4203A-C02 TOF 传感模组的二进制帧协议。
 * 通信格式：默认 9600 波特率，8N1，3.3V TTL。
 * 帧结构：7E + 长度(2字节,大端) + 传感指令(FF 0B) + 命令码 + 参数 + 累加和(低字节) + EF，
 * 与 WTSerial 核心 WT_SERIAL_LEN_2BYTE + WT_SERIAL_VERIFY_SUM 帧格式一致。
 * 参考文档：WT4203A-C02 TOF 传感模组说明书 V1.02（2.3 串口指令）
 *
 * 使用示例：
 *   SoftwareSerialAdapter soft(3, 4);   // RX=D3, TX=D4
 *   WT4203A tof(soft);
 *   tof.begin(9600);
 *   tof.setTriggerDistance(300);        // 触发距离 300mm
 *   int16_t dist = tof.queryDistance(); // 实时距离，单位 mm
 */
#ifndef WT4203A_h
#define WT4203A_h

#include "WTSerial.h"

#ifdef ARDUINO
#include <Arduino.h>
#endif

// ****************************************
// 命令码（对应说明书 2.3 串口指令）
// ****************************************
typedef enum
{
    WT4203A_SET_TRIGGER_DIST   = 0xC1, ///< 设置触发亮灯距离
    WT4203A_QUERY_TRIGGER_DIST = 0xC2, ///< 查询触发亮灯距离
    WT4203A_SET_TRIGGER_LEVEL  = 0xC3, ///< 设置触发输出电平
    WT4203A_QUERY_TRIGGER_LEVEL= 0xC4, ///< 查询触发输出电平
    WT4203A_SET_WORK_MODE      = 0xC5, ///< 设置工作模式
    WT4203A_QUERY_WORK_MODE    = 0xC6, ///< 查询工作模式
    WT4203A_SET_LP_INTERVAL    = 0xC7, ///< 设置低功耗检测频率
    WT4203A_QUERY_LP_INTERVAL  = 0xC8, ///< 查询低功耗检测频率
    WT4203A_QUERY_DISTANCE     = 0xC9, ///< 查询实时检测距离
    WT4203A_QUERY_MODULE_INFO  = 0xCA, ///< 查询模块信息
    WT4203A_QUERY_PROJECT_ID   = 0xCB, ///< 查询工程编号
    WT4203A_CROSSTALK_CALIB    = 0xD1  ///< 串扰标定
} WT4203A_CMD;

// ****************************************
// 工作模式（AT C5 参数）
// ****************************************
#define TOF_WORK_HIGH_SPEED 0x01 ///< 高速模式（默认）
#define TOF_WORK_LOW_POWER  0x02 ///< 低功耗模式
#define TOF_WORK_DEEP_SLEEP 0x03 ///< 深度睡眠模式

// ****************************************
// 低功耗检测间隔（C7 参数，睡眠时间 = 250ms * data）
// ****************************************
#define TOF_LP_250MS  0x01 ///< 250ms
#define TOF_LP_500MS  0x02 ///< 500ms
#define TOF_LP_750MS  0x03 ///< 750ms
#define TOF_LP_1000MS 0x04 ///< 1000ms（默认，时间越长平均功耗越低）

// ****************************************
// 触发输出电平（C3 参数）
// ****************************************
#define TOF_LEVEL_LOW  0x00 ///< 低电平
#define TOF_LEVEL_HIGH 0x01 ///< 高电平（默认）

// ****************************************
// 参数范围
// ****************************************
#define TOF_TRIGGER_DIST_MIN_MM 20   ///< 触发距离下限（按测距范围 2~500cm 推定）
#define TOF_TRIGGER_DIST_MAX_MM 5000 ///< 触发距离上限（按测距范围 2~500cm 推定）

// ****************************************
// 主类
// ****************************************
class WT4203A : public WTSerial
{
  public:
    /**
     * @brief 构造函数
     * @param serial 串口接口（HardwareSerialAdapter / SoftwareSerialAdapter）
     */
    explicit WT4203A(SerialInterface& serial)
        : WTSerial(serial),
          responseTimeoutMs_(200),
          outPin_(255)
    {
        setFrameFormat(WT_SERIAL_LEN_2BYTE, WT_SERIAL_VERIFY_SUM);
    }

    // ================================================================
    // 配置指令（设置类均带断电记忆；返回 false=参数越界/应答失败/超时）
    // ================================================================

    /**
     * @brief 设置触发亮灯距离（C1）
     * @param mm 距离，单位 mm（推荐 20~5000，默认 300mm）
     * @return true 设置成功
     */
    bool setTriggerDistance(uint16_t mm);

    /**
     * @brief 设置触发输出电平（C3）
     * @param level TOF_LEVEL_HIGH（进入触发距离输出高，默认）/ TOF_LEVEL_LOW
     * @return true 设置成功
     */
    bool setTriggerLevel(uint8_t level);

    /**
     * @brief 设置工作模式（C5）
     * @param mode TOF_WORK_HIGH_SPEED / TOF_WORK_LOW_POWER / TOF_WORK_DEEP_SLEEP
     * @return true 设置成功
     */
    bool setWorkMode(uint8_t mode);

    /**
     * @brief 设置低功耗检测间隔（C7）
     * @param unit TOF_LP_250MS ~ TOF_LP_1000MS（睡眠时间 = 250ms * unit）
     * @return true 设置成功
     */
    bool setLpInterval(uint8_t unit);

    /**
     * @brief 串扰标定（D1），建议盖板装配完成后执行一次
     * @return true 标定成功
     */
    bool crosstalkCalibrate();

    // ================================================================
    // 查询指令（失败返回 -1）
    // ================================================================

    /**
     * @brief 查询触发亮灯距离（C2）
     * @return 距离（mm），-1=失败
     */
    int16_t queryTriggerDistance();

    /**
     * @brief 查询触发输出电平（C4）
     * @return TOF_LEVEL_HIGH / TOF_LEVEL_LOW，-1=失败
     */
    int8_t queryTriggerLevel();

    /**
     * @brief 查询工作模式（C6）
     * @return TOF_WORK_HIGH_SPEED / TOF_WORK_LOW_POWER / TOF_WORK_DEEP_SLEEP，-1=失败
     */
    int8_t queryWorkMode();

    /**
     * @brief 查询低功耗检测间隔（C8）
     * @return TOF_LP_250MS ~ TOF_LP_1000MS，-1=失败
     */
    int8_t queryLpInterval();

    /**
     * @brief 查询实时检测距离（C9）
     * @return 距离（mm，0~5000），-1=失败
     */
    int16_t queryDistance();

    // ================================================================
    // 字符串查询（复制到调用方缓冲区并补 '\0'；缓冲不足返回 false）
    // ================================================================

    /**
     * @brief 查询模块信息（CA），如 "WT4203A_C02"（11 字符，缓冲建议 ≥16）
     * @param buf 输出缓冲区
     * @param bufSize 缓冲区大小（含 '\0'）
     * @return true 查询成功
     */
    bool queryModuleInfo(char* buf, uint8_t bufSize);

    /**
     * @brief 查询工程编号（CB），如 "WTU260518-1E0-S-RD01V1.00"（25 字符，缓冲建议 ≥32）
     * @param buf 输出缓冲区
     * @param bufSize 缓冲区大小（含 '\0'）
     * @return true 查询成功
     */
    bool queryProjectId(char* buf, uint8_t bufSize);

    // ================================================================
    // OUT 触发脚辅助（仅 Arduino 环境；OUT 为模组硬件电平输出，不经 UART）
    // ================================================================
#ifdef ARDUINO
    /**
     * @brief 绑定模组 OUT 触发脚（MCU 侧输入引脚）
     * @param pin 引脚编号
     */
    void beginTriggerOut(uint8_t pin);

    /**
     * @brief 读取 OUT 触发脚电平（进入触发距离为设定电平，默认高）
     * @return true 处于触发状态
     */
    bool readTriggerOut();
#endif

    /**
     * @brief 设置应答等待超时（毫秒）
     * @param timeoutMs 超时时间，默认 200ms（9600 波特率下最长应答帧约 32ms）
     */
    void setResponseTimeout(unsigned long timeoutMs) { responseTimeoutMs_ = timeoutMs; }

  private:
    /**
     * @brief 发送命令并等待应答
     *
     * 发送 [FF 0B cmd params...] 帧，轮询 receive() 直到收到完整应答或超时。
     * 应答帧经核心状态机校验累加和与结束码后为 [FF 0B cmd 参数...]。
     * 命令码匹配规则：应答 cmd == 请求 cmd；例外：工程编号查询（CB）的固件
     * 应答命令字节为 CA（说明书 V1.02 示例且校验和按 CA 自洽），一并接受。
     *
     * @param cmd 命令码
     * @param params 参数（可为 NULL）
     * @param paramLen 参数长度
     * @param resp 输出参数区（应答帧参数部分，不含 FF 0B 与命令码）
     * @param respLen 输出参数长度
     * @param timeoutMs 应答超时（毫秒）
     * @return true 收到合法应答
     */
    bool transact(uint8_t cmd, const uint8_t* params, uint8_t paramLen,
                  uint8_t* resp, uint8_t& respLen, unsigned long timeoutMs);

    /**
     * @brief 判断应答帧命令码是否匹配请求命令码
     * @param reqCmd 请求命令码
     * @param respCmd 应答帧命令码
     * @return true 匹配
     */
    static bool isCmdMatch(uint8_t reqCmd, uint8_t respCmd);

    /**
     * @brief 设置类命令通用流程：发送并校验 1 字节状态应答（0x00=成功）
     * @param cmd 命令码
     * @param params 参数（可为 NULL）
     * @param paramLen 参数长度
     * @return true 设置成功
     */
    bool setCommand(uint8_t cmd, const uint8_t* params, uint8_t paramLen);

    /**
     * @brief 字符串查询通用流程：提取 ASCII 应答并补 '\0'
     * @param cmd 命令码
     * @param buf 输出缓冲区
     * @param bufSize 缓冲区大小（含 '\0'）
     * @return true 查询成功
     */
    bool queryString(uint8_t cmd, char* buf, uint8_t bufSize);

    unsigned long responseTimeoutMs_; ///< 应答等待超时（毫秒）
    uint8_t outPin_;                  ///< OUT 触发脚引脚号（255=未绑定）
};

#endif
