/**
 * @file WT2605C.h
 * @author Zhou Gang (835825500@qq.com)
 * @brief WT2605C-32N 蓝牙音频模块 AT 指令集驱动
 * @version 0.1
 * @date 2026-06-17
 * @copyright Copyright (c) 2026 Waytronic Technology Co., Ltd.
 *
 * 本驱动适配 WT2605C-32N 蓝牙音频模块的 AT 指令集协议。
 * 通信格式：8N1，纯 ASCII 文本指令，以 "\r\n" 结尾，无需校验和帧头。
 * 参考文档：WT2605C-32N 蓝牙系列播放指令表 V1.02
 *
 * 使用示例：
 *   SoftwareSerialAdapter soft(3, 4);   // RX=D3, TX=D4
 *   WT2605C wt(soft);
 *   wt.begin(9600);
 *   wt.playByIndex(LOGO_SD, 1);
 *   delay(3000);
 *   int vol = wt.queryVolume();
 */
#ifndef WT2605C_h
#define WT2605C_h

#include "WTSerial.h"

#ifndef ARDUINO
#include <string.h>
#define strncpy_P strncpy
#endif

// ****************************************
// 盘符常量（对应 AT 指令 [logo] 参数）
// ****************************************
#define LOGO_FLASH  "fat_nor"  ///< Flash 片外语音盘符
#define LOGO_SD     "sd0"      ///< TF/SD 卡盘符
#define LOGO_UDISK  "udisk0"   ///< U 盘盘符

// ****************************************
// 循环播放模式（AT+REPEATMODE=[mode]）
// ****************************************
#define REPEAT_ALL     1  ///< 所有曲目循环
#define REPEAT_ONE     2  ///< 单曲循环
#define REPEAT_FOLDER  3  ///< 文件夹循环
#define REPEAT_RANDOM  4  ///< 随机播放
#define REPEAT_ONCE    5  ///< 单曲不循环（默认）

// ****************************************
// AT 结果码（与基类返回码一致）
// ****************************************
#define AT_OK         0   ///< 指令执行成功
#define AT_ERR_CMD    1   ///< 错误指令
#define AT_ERR_PARAM  2   ///< 错误参数
#define AT_ERR_NODEV  6   ///< 没有找到指定设备
#define AT_ERR_OFFLINE 7  ///< 设备不在线错误
#define AT_ERR_RD     8   ///< 设备读错误
#define AT_ERR_SCAN   9   ///< 设备扫描失败
#define AT_ERR_NOF    10  ///< 没有找到文件
#define AT_ERR_FRD    12  ///< 文件读错误
#define AT_ERR_MODE   13  ///< 模式不符

// ****************************************
// 主类
// ****************************************
class WT2605C : public WTSerial
{
  public:
    /**
     * @brief 构造函数
     * @param serial 串口接口（SoftwareSerialAdapter / HardwareSerialAdapter）
     */
    explicit WT2605C(SerialInterface& serial) : WTSerial(serial) {}

    // ================================================================
    // 1. 播放控制（表 1，PDF 2.1.1-2.1.21）
    // ================================================================

    /**
     * @brief 指定盘符索引播放（AT+PLAY=[logo],[index]）
     * @param logo 盘符字符串（LOGO_FLASH/LOGO_SD/LOGO_UDISK）
     * @param index 文件索引（1~N）
     */
    void playByIndex(const char* logo, uint16_t index);

    /**
     * @brief 指定根目录文件名播放（AT+SPLAY=[logo],[name]）
     * @param logo 盘符字符串
     * @param name 短文件名（如 "0011.mp3"），最长 8 字符
     */
    void playByName(const char* logo, const char* name);

    /**
     * @brief 指定文件夹内-文件名播放（AT+SPLAY=[logo],[path],[name]）
     * @param logo 盘符字符串
     * @param path 路径（如 "/WCZY1"）
     * @param name 短文件名
     */
    void playByPath(const char* logo, const char* path, const char* name);

    /**
     * @brief 指定文件夹内索引播放（AT+FPLAY=[logo],[path],[index]）
     * @param logo 盘符字符串
     * @param path 路径
     * @param index 文件夹内索引（1~N）
     */
    void playByFolderIndex(const char* logo, const char* path, uint16_t index);

    /**
     * @brief 暂停/恢复播放（AT+PP）
     */
    void playPause();

    /**
     * @brief 停止播放（AT+STOP）
     */
    void stop();

    /**
     * @brief 下一曲（AT+NEXT）
     */
    void next();

    /**
     * @brief 上一曲（AT+PREV）
     */
    void prev();

    /**
     * @brief 音量设置（AT+VOL=[value]）
     * @param value 音量等级 0~31，0=静音，31=最大
     */
    void setVolume(uint8_t value);

    /**
     * @brief 音量 +1（AT+VOLUP）
     */
    void volumeUp();

    /**
     * @brief 音量 -1（AT+VOLDOWN）
     */
    void volumeDown();

    /**
     * @brief 音量查询（AT+VOL?）
     * @return 0~31 音量值，-1=查询失败
     */
    int8_t queryVolume();

    /**
     * @brief 设置播放模式（AT+REPEATMODE=[mode]）
     * @param mode REPEAT_ALL/REPEAT_ONE/REPEAT_FOLDER/REPEAT_RANDOM/REPEAT_ONCE
     */
    void setRepeatMode(uint8_t mode);

    /**
     * @brief 插播指令（AT+STEPINPLAY=[logo],[index]）
     */
    void stepInPlay(const char* logo, uint16_t index);

    /**
     * @brief 组合播放（AT+GROUPPLAY=[logo],[name1],[name2]...）
     * @param logo 盘符
     * @param names 短文件名数组（最多 5 个）
     * @param count 文件名数量
     */
    void groupPlay(const char* logo, const char* const* names, uint8_t count);

    // ================================================================
    // 2. 时间/盘符查询（表 1，PDF 2.1.22-2.1.30）
    // ================================================================

    /**
     * @brief 查询当前播放文件总时长（AT+TOTALTIME?），单位秒
     * @return 总时长，-1=失败
     */
    int32_t queryTotalTime();

    /**
     * @brief 查询当前已播放时长（AT+CURTIME?），单位秒
     */
    int32_t queryCurrentTime();

    /**
     * @brief 切换工作盘符（AT+CHANGE_DEV），优先级 SD>UDISK>FLASH
     */
    void changeDevice();

    /**
     * @brief 获取当前工作盘符（AT+CHANGE_DEV?）
     * @return 盘符字符串，NULL=失败
     */
    const char* queryCurrentDevice();

    /**
     * @brief 获取在线盘符（AT+GETALLDEV?）
     */
    const char* queryAllDevices();

    /**
     * @brief 切换工作模式 3↔4（AT+CHMODE）
     */
    void toggleWorkMode();

    /**
     * @brief 设置工作模式（AT+CHMODE=[mode]）
     * @param mode 3=BT, 4=MUSIC
     */
    void setWorkMode(uint8_t mode);

    /**
     * @brief 查询当前工作模式（AT+CHMODE?）
     * @return 3=BT, 4=MUSIC, 0=失败
     */
    uint8_t queryWorkMode();

    /**
     * @brief 设置 BUSY 引脚电平（AT+BUSY=[value]）
     */
    void setBusy(uint8_t value);

    /**
     * @brief 查询 BUSY 引脚状态（AT+BUSY?）
     * @return 0=空闲, 1=忙, -1=失败
     */
    int8_t queryBusy();

    // ================================================================
    // 3. IO 控制（PDF 2.1.31-2.1.32）
    // ================================================================
    void setIO(uint8_t index, uint8_t value);
    int8_t queryIO(uint8_t index);

    // ================================================================
    // 4. 状态/版本/电源（PDF 2.1.33-2.1.36）
    // ================================================================
    int8_t queryBatteryPercent();
    const char* queryFirmwareVersion();
    void powerOff();
    void otaUpgrade(const char* logo);

    // ================================================================
    // 5. 文件管理（PDF 2.1.37-2.1.51）
    // ================================================================
    void copyAll(const char* slogo, const char* dogo);
    void copyType(const char* slogo, const char* dlogo, char type);
    void copyDel(const char* slogo, const char* dlogo, char type);
    void copyAuto(const char* slogo, const char* dlogo, char type1, char type2);
    void copyOne(const char* slogo, const char* dlogo, const char* name);
    void delOne(const char* logo, const char* name);
    void delType(const char* logo, char type);
    void delAll(const char* logo);
    void readNameList(const char* logo, char ch);
    void readFileInfo(const char* logo, const char* name);
    void readFile(const char* logo, const char* name, uint32_t saddr, uint16_t len);
    void fileCreate(const char* logo, const char* name, uint8_t mode);
    void fileWriteEnable();
    void fileWriteEnd();
    void fileSetTimeout(uint16_t timeoutMs);

    // ================================================================
    // 6. 系统命令（PDF 2.1.52-2.1.56 + 2.1.37 等附加）
    // ================================================================

    /**
     * @brief 获取音频/蓝牙状态（AT+GETSTA?）
     * @return 状态码字符串（调用方解析），NULL=失败
     */
    const char* queryStatus();

    /**
     * @brief 设置波特率（AT+BAUD=[baud]），掉电记忆
     * @param baud 9600/19200/38400/115200/230400/460800/500000/600000/921600
     */
    void setBaudRate(uint32_t baud);

    /**
     * @brief 查询波特率（AT+BAUD?）
     * @return 波特率值，0=失败
     */
    uint32_t queryBaudRate();

    /**
     * @brief 软件重启（AT+REBOOT=1）
     */
    void reboot();

    /**
     * @brief 数据复位（AT+RESET=1）
     */
    void reset();

    /**
     * @brief 容量查询（AT+SPACE=[logo]）
     */
    const char* querySpace(const char* logo);

    /**
     * @brief 总曲目数查询（AT+TOTALNUM_MUSIC=[logo]）
     */
    int32_t queryTotalMusic(const char* logo);

    /**
     * @brief 通讯模式切换（AT+CMD_MODE=[mode]）
     * @param mode 1=AT, 2=16进制, 3=AT+16进制
     */
    void setCmdMode(uint8_t mode);

    /**
     * @brief 格式化盘符（AT+FORMAT_LOGO=[logo]），仅支持 flash
     */
    void formatLogo(const char* logo);

    // ================================================================
    // 7. 音频蓝牙指令（表 2，PDF 1.1.3 + 3.1）
    // ================================================================
    void edrOn();
    void edrOff();
    uint8_t queryEdrState();
    void setEdrAddr(const char* bdaddr);
    const char* queryEdrAddr();
    void setEdrName(const char* name);
    const char* queryEdrName();
    void setComplete(uint8_t value);
    void setEdrTxPower(uint8_t level);
    void edrDisconnect();
    void edrConnInfoClear();
    uint8_t queryEdrConnState();
    void phoneAnswer(uint8_t value);
    void phoneShowNumber(uint8_t value);
    void phoneCallLast();
    void setAutoAnswer(uint8_t value);
    void setFF(uint8_t step);
    void setFR(uint8_t step);
    const char* queryMusicName();
    int32_t queryMusicTotalTime();
    void setTelNo(uint8_t sta);
    void setLRC(uint8_t sta);

    // ================================================================
    // 8. 数据蓝牙指令（表 3，PDF 1.1.4 + 4.2）
    // ================================================================
    void bleOn();
    void bleOff();
    const char* queryBleAddr();
    void setBleName(const char* name);
    const char* queryBleName();
    void setBleMode(uint8_t mode);
    uint8_t queryBleMode();
    void setBleTxPower(uint8_t level);
    void bleDisconnect(uint8_t cid);
    void bleConnByName(uint8_t nameLen, const char* name);
    void bleConnByAddr(const char* bdaddr);
    void bleCancelConn();
    const char* queryBleState();
    void attSend(const char* data);
    void attQuery();
    void setAdvEnable(uint8_t adv);
    uint8_t queryAdvEnable();
    void setAdvParam(uint16_t advInterval);
    uint16_t queryAdvParam();
    void setAdvData(const char* data);
    const char* queryAdvData();
    void setSrData(const char* data);
    const char* querySrData();
    void setConnParam(uint16_t intMin, uint16_t intMax, uint16_t latency, uint16_t timeout);
    void setScanParam(uint16_t interval, uint16_t window);
    void scanByName(int8_t rssi, uint8_t nameLen, const char* name);
    void scanByUuid(int8_t rssi, const char* uuid);
    void setScanEnable(uint8_t en);
    uint8_t queryScanEnable();
    void enableCcc(const char* attHandle, uint8_t typ);
    void attRead(const char* attHandle, uint8_t typ);
    void attWrite(const char* attHandle, const char* data);
    void attWriteNoRsp(const char* attHandle, const char* data);
    void setPassword(const char* newPassword);
    const char* queryPassword();
    void setMtu(uint16_t data);
    uint16_t queryMtu();
    void askMtu(uint8_t ch);
    const char* queryUuid();
    const char* queryDtuState();
    void setPowerUpDtu(uint8_t en);
    int8_t queryRssi();
    void setDtuMode(uint8_t en);

    // ================================================================
    // 9. 语音控制指令（表 4，PDF 1.1.5 + 5.1）
    // ================================================================
    void asrOn();
    void asrOff();
    void setAsrMusic(uint8_t on);
    void setAsrMode(uint8_t mode);
    void setExitTime(uint16_t time100ms);
    uint16_t queryExitTime();
    void setVptCmdBuf(uint8_t saddr, const int8_t* data, uint8_t count);
    const char* queryVptCmdBuf();
    uint8_t queryAsrState();

  private:
    // ----- 内部发送 -----
    void sendLine(const char* line);
    void sendFmt(const char* fmt, ...);

    // ----- 响应接收 -----
    /**
     * @brief 读取一行响应（以 \r\n 结尾），最大 255 字节
     * @param buf 输出缓冲
     * @param bufSize 缓冲大小
     * @param timeoutMs 超时（毫秒）
     * @return true=收到完整一行, false=超时
     */
    bool readLine(char* buf, uint16_t bufSize, unsigned long timeoutMs = 1000);

    /**
     * @brief 读取响应行（多次直到收到 OK 或超时）
     * @return 最后一行非空内容（指针到 static responseBuf_）
     */
    const char* readResponse(unsigned long timeoutMs = 1000);

    // 静态响应缓冲（查询类命令共享）
    static char responseBuf_[256];
};

#endif
