/**
 * @brief WT2605C-32N 蓝牙音频模块 AT 指令集测试
 *
 * 硬件接线（Arduino Uno）：
 *   D3 (SOFT_RX)  <-- WT2605C TX
 *   D4 (SOFT_TX)  --> WT2605C RX
 *   5V            --> WT2605C VCC
 *   GND           --> WT2605C GND
 *
 * 配置开关：
 *   - TEST_SD_CARD 0  默认：跳过 SD 卡本地播放测试（需要插入 SD 卡+喇叭）
 *   - TEST_SD_CARD 1  启用：完整测试 SD/Flash 本地播放（需要 SD 卡+MP3 文件）
 *
 * 提示：
 *   - 芯片默认 115200 baud。SoftwareSerial 在 115200 接收会偶发丢字节（Uno 硬件限制）。
 *   - 写入命令不受影响，查询响应在丢包时可能不完整（响应会乱序/错位）。
 *   - 如需稳定查询响应，建议改用硬件串口（Uno 的 Serial 0/1 脚）或换 Mega/ESP32。
 *
 * 运行方式：
 *   - 串口监视器打开后，按 k+Enter 逐步 / 按 a+Enter 全自动
 *   - 跑完全部命令约需 3-5 分钟（无 SD 卡场景）
 */
#include <Arduino.h>
#include "WTSerial.h"
#include "WT2605C.h"

// ============= 配置开关 =============
#define TEST_SD_CARD  0   // 0=跳过 SD 卡本地播放测试  1=启用（需要 SD 卡+喇叭+MP3）
// ====================================

#define SOFT_SERIAL_RX 3
#define SOFT_SERIAL_TX 4
#define DEBUG_BAUD     115200
#define WT_BAUD        115200

SoftwareSerialAdapter softSerial(SOFT_SERIAL_RX, SOFT_SERIAL_TX);
WT2605C wt(softSerial);

static uint32_t stepIdx = 0;
static bool autoMode = false;

void pauseIfNotAuto(const __FlashStringHelper* msg) {
    Serial.println();
    Serial.print(F("[STEP "));
    Serial.print(++stepIdx);
    Serial.print(F("] "));
    Serial.println(msg);
    if (!autoMode) {
        Serial.println(F("    按 k+Enter 继续 / 输入 a+Enter 进入全自动模式"));
        while (!Serial.available()) { delay(10); }
        char c = Serial.read();
        while (Serial.available() && Serial.read() != '\n') { /* flush */ }
        if (c == 'a' || c == 'A') {
            autoMode = true;
            Serial.println(F("    [AUTO MODE ON]"));
        }
    }
    delay(200);
}

void showQuery(const __FlashStringHelper* label, const char* val) {
    Serial.print(F("    "));
    Serial.print(label);
    Serial.print(F(" = "));
    if (val && val[0]) {
        Serial.println(val);
    } else {
        Serial.println(F("(空/丢包)"));
    }
}

void setup() {
    Serial.begin(DEBUG_BAUD);
    delay(300);

    Serial.println();
    Serial.println(F("========================================"));
    Serial.print(F("  WT2605C-32N AT 指令测试"));
#if TEST_SD_CARD == 0
    Serial.println();
    Serial.println(F("  SD 卡场景已跳过 (TEST_SD_CARD=0)"));
    Serial.println(F("  启用请改 example 顶部 TEST_SD_CARD=1"));
#else
    Serial.println(F("  完整模式 (TEST_SD_CARD=1)"));
    Serial.println(F("  需要：SD 卡 + 喇叭 + MP3 文件"));
#endif
    Serial.println(F("  按 k+Enter 逐步 / a+Enter 全自动"));
    Serial.println(F("========================================"));

    pauseIfNotAuto(F("初始化串口 (115200)"));
    wt.begin(WT_BAUD);
    delay(500);

    pauseIfNotAuto(F("查询固件版本 (AT+GVER?)"));
    showQuery(F("GVER"), wt.queryFirmwareVersion());

    pauseIfNotAuto(F("查询工作模式 (AT+CHMODE?)"));
    Serial.print(F("    MODE = "));
    Serial.println(wt.queryWorkMode());

    pauseIfNotAuto(F("切换到音乐模式 (AT+CHMODE=4)"));
    wt.setWorkMode(4);
    delay(300);

    pauseIfNotAuto(F("音量设为 20 (AT+VOL=20)"));
    wt.setVolume(20);
    delay(200);

    pauseIfNotAuto(F("查询音量 (AT+VOL?)"));
    Serial.print(F("    VOL = "));
    Serial.println(wt.queryVolume());

    pauseIfNotAuto(F("设置循环模式=所有曲目循环 (AT+REPEATMODE=1)"));
    wt.setRepeatMode(REPEAT_ALL);

    pauseIfNotAuto(F("音量+1 (AT+VOLUP)"));
    wt.volumeUp();
    delay(200);

    pauseIfNotAuto(F("音量-1 (AT+VOLDOWN)"));
    wt.volumeDown();
    delay(200);

#if TEST_SD_CARD == 1
    // ================ SD 卡本地播放场景 ================
    pauseIfNotAuto(F("查询当前盘符 (AT+CHANGE_DEV?)"));
    showQuery(F("CUR_DEV"), wt.queryCurrentDevice());

    pauseIfNotAuto(F("查询在线盘符 (AT+GETALLDEV?)"));
    showQuery(F("ALL_DEV"), wt.queryAllDevices());

    pauseIfNotAuto(F("切换工作盘符 (AT+CHANGE_DEV)"));
    wt.changeDevice();
    delay(500);

    pauseIfNotAuto(F("查询 SD 总曲目数 (AT+TOTALNUM_MUSIC=sd0)"));
    Serial.print(F("    SD 总曲目 = "));
    Serial.println(wt.queryTotalMusic(LOGO_SD));

    pauseIfNotAuto(F("查询 Flash 总曲目数 (AT+TOTALNUM_MUSIC=fat_nor)"));
    Serial.print(F("    Flash 总曲目 = "));
    Serial.println(wt.queryTotalMusic(LOGO_FLASH));

    pauseIfNotAuto(F("SD 卡根目录播放第 1 首 (AT+PLAY=sd0,1)"));
    wt.playByIndex(LOGO_SD, 1);
    delay(2000);
    Serial.print(F("    CUR_TIME = "));
    Serial.print(wt.queryCurrentTime());
    Serial.print(F("s / TOTAL = "));
    Serial.print(wt.queryTotalTime());
    Serial.println(F("s"));

    pauseIfNotAuto(F("下一首 (AT+NEXT)"));
    wt.next();
    delay(2000);

    pauseIfNotAuto(F("上一首 (AT+PREV)"));
    wt.prev();
    delay(2000);

    pauseIfNotAuto(F("暂停/恢复 (AT+PP)"));
    wt.playPause();
    delay(1500);
    wt.playPause();
    delay(1500);

    pauseIfNotAuto(F("按文件名播放 (AT+SPLAY=sd0,0011.mp3)"));
    wt.playByName(LOGO_SD, "0011.mp3");
    delay(2000);

    pauseIfNotAuto(F("按文件夹内文件名播放 (AT+SPLAY=sd0,/WCZY1/0005.mp3)"));
    wt.playByPath(LOGO_SD, "/WCZY1", "0005.mp3");
    delay(2000);

    pauseIfNotAuto(F("按文件夹内索引播放 (AT+FPLAY=sd0,/WCZY1,1)"));
    wt.playByFolderIndex(LOGO_SD, "/WCZY1", 1);
    delay(2000);

    pauseIfNotAuto(F("插播 (AT+STEPINPLAY=sd0,2)"));
    wt.stepInPlay(LOGO_SD, 2);
    delay(2000);

    pauseIfNotAuto(F("组合播放 (AT+GROUPPLAY=sd0,0011.mp3,0012.mp3)"));
    const char* names[] = {"0011.mp3", "0012.mp3"};
    wt.groupPlay(LOGO_SD, names, 2);
    delay(2000);

    pauseIfNotAuto(F("停止播放 (AT+STOP)"));
    wt.stop();
    delay(500);
#endif  // TEST_SD_CARD

    // ================ 蓝牙 EDR 音频控制 (表 2) ================
    pauseIfNotAuto(F("打开 EDR 蓝牙 (AT+EDRON)"));
    wt.edrOn();
    delay(300);

    pauseIfNotAuto(F("查询 EDR 状态 (AT+EDRSTA?)"));
    Serial.print(F("    EDR_STATE = 0x"));
    Serial.println(wt.queryEdrState(), HEX);

    pauseIfNotAuto(F("查询 EDR 地址 (AT+EDRADDR?)"));
    showQuery(F("EDR_ADDR"), wt.queryEdrAddr());

    pauseIfNotAuto(F("查询 EDR 名称 (AT+EDRNAME?)"));
    showQuery(F("EDR_NAME"), wt.queryEdrName());

    pauseIfNotAuto(F("设置 EDR 发射功率=7 (AT+EDRTXPOWER=7)"));
    wt.setEdrTxPower(7);

    pauseIfNotAuto(F("设置 EDR 模式=可发现可连接 (AT+COMPLETE=3)"));
    wt.setComplete(3);

    pauseIfNotAuto(F("设置自动接听=禁止 (AT+AUTOANSWER=0)"));
    wt.setAutoAnswer(0);

    pauseIfNotAuto(F("设置音乐快进 10 秒 (AT+FF=10)"));
    wt.setFF(10);

    pauseIfNotAuto(F("设置音乐快退 10 秒 (AT+FR=10)"));
    wt.setFR(10);

    pauseIfNotAuto(F("查询音乐文件名 (AT+MUSICNAME?)"));
    showQuery(F("MUSIC_NAME"), wt.queryMusicName());

    pauseIfNotAuto(F("查询音乐总时长 (AT+TOTALTIME?)"));
    Serial.print(F("    TOTAL = "));
    Serial.print(wt.queryMusicTotalTime());
    Serial.println(F("s"));

    pauseIfNotAuto(F("关闭歌词推送 (AT+LRC=0)"));
    wt.setLRC(0);

    pauseIfNotAuto(F("开启来电显示 (AT+PNUMBER=1)"));
    wt.phoneShowNumber(1);

    pauseIfNotAuto(F("接听电话指令 (AT+PHONEINCOME=1)"));
    wt.phoneAnswer(1);

    pauseIfNotAuto(F("挂断电话指令 (AT+PHONEINCOME=2)"));
    wt.phoneAnswer(2);

    // ================ 数据蓝牙 BLE ================
    pauseIfNotAuto(F("打开 BLE (AT+BLEON)"));
    wt.bleOn();
    delay(300);

    pauseIfNotAuto(F("查询 BLE 地址 (AT+BLEADDR?)"));
    showQuery(F("BLE_ADDR"), wt.queryBleAddr());

    pauseIfNotAuto(F("查询 BLE 名称 (AT+BLENAME?)"));
    showQuery(F("BLE_NAME"), wt.queryBleName());

    pauseIfNotAuto(F("设置 BLE 从机模式 (AT+BLEMODE=1)"));
    wt.setBleMode(1);

    pauseIfNotAuto(F("查询 BLE 模式 (AT+BLEMODE?)"));
    Serial.print(F("    BLE_MODE = "));
    Serial.println(wt.queryBleMode());

    pauseIfNotAuto(F("设置 BLE 发射功率=9 (AT+BLETXPOWER=9)"));
    wt.setBleTxPower(9);

    pauseIfNotAuto(F("开启广播 (AT+ADV=1)"));
    wt.setAdvEnable(1);
    delay(300);

    pauseIfNotAuto(F("查询广播状态 (AT+ADV?)"));
    Serial.print(F("    ADV = "));
    Serial.println(wt.queryAdvEnable());

    pauseIfNotAuto(F("设置广播间隔 (AT+ADVPARAM=800)"));
    wt.setAdvParam(800);

    pauseIfNotAuto(F("设置 MTU=512 (AT+MTU=512)"));
    wt.setMtu(512);

    pauseIfNotAuto(F("查询 MTU (AT+MTU?)"));
    Serial.print(F("    MTU = "));
    Serial.println(wt.queryMtu());

    pauseIfNotAuto(F("请求交换 MTU (AT+ASK_MTU=1)"));
    wt.askMtu(1);

    pauseIfNotAuto(F("查询透传 UUID (AT+UUID?)"));
    showQuery(F("UUID"), wt.queryUuid());

    pauseIfNotAuto(F("查询透传状态 (AT+DTUSTA?)"));
    showQuery(F("DTU_STA"), wt.queryDtuState());

    pauseIfNotAuto(F("关闭上电自动透传 (AT+POWERUP_DTU=0)"));
    wt.setPowerUpDtu(0);

    pauseIfNotAuto(F("退出透传模式 (AT+DTUMODE=0)"));
    wt.setDtuMode(0);

    pauseIfNotAuto(F("查询信号强度 (AT+RSSI?)"));
    Serial.print(F("    RSSI = "));
    Serial.println(wt.queryRssi());

    pauseIfNotAuto(F("关闭广播 (AT+ADV=0)"));
    wt.setAdvEnable(0);
    delay(200);

    pauseIfNotAuto(F("关闭 BLE (AT+BLEOFF)"));
    wt.bleOff();
    delay(200);

    pauseIfNotAuto(F("关闭 EDR (AT+EDROFF)"));
    wt.edrOff();
    delay(200);

    // ================ 语音控制 (ASR) ================
    pauseIfNotAuto(F("开启识别语音播报 (AT+ASRMUSIC=1)"));
    wt.setAsrMusic(1);

    pauseIfNotAuto(F("设置等待唤醒模式 (AT+ASRMODE=0)"));
    wt.setAsrMode(0);

    pauseIfNotAuto(F("设置退出时间 10 秒 (AT+EXITTIME=100)"));
    wt.setExitTime(100);

    pauseIfNotAuto(F("查询退出时间 (AT+EXITTIME?)"));
    Serial.print(F("    EXIT_TIME = "));
    Serial.print(wt.queryExitTime());
    Serial.println(F(" (x100ms)"));

    pauseIfNotAuto(F("查询 ASR 状态 (AT+ASRSTA?)"));
    Serial.print(F("    ASR_STATE = "));
    Serial.println(wt.queryAsrState());

    pauseIfNotAuto(F("开启识别 (AT+ASRON)"));
    wt.asrOn();
    delay(300);

    pauseIfNotAuto(F("关闭识别 (AT+ASROFF)"));
    wt.asrOff();
    delay(200);

    // ================ 系统命令 ================
    pauseIfNotAuto(F("查询波特率 (AT+BAUD?)"));
    Serial.print(F("    BAUD = "));
    Serial.println(wt.queryBaudRate());

    pauseIfNotAuto(F("获取状态 (AT+GETSTA?)"));
    showQuery(F("STA"), wt.queryStatus());

    pauseIfNotAuto(F("查询电量 (AT+VBATPCT?)"));
    Serial.print(F("    BATTERY = "));
    Serial.print(wt.queryBatteryPercent());
    Serial.println(F("%"));

    pauseIfNotAuto(F("查询 BUSY 状态 (AT+BUSY?)"));
    Serial.print(F("    BUSY = "));
    Serial.println(wt.queryBusy());

    pauseIfNotAuto(F("查询在线盘符 (AT+GETALLDEV?)"));
    showQuery(F("ALL_DEV"), wt.queryAllDevices());

    pauseIfNotAuto(F("查询当前盘符 (AT+CHANGE_DEV?)"));
    showQuery(F("CUR_DEV"), wt.queryCurrentDevice());

    pauseIfNotAuto(F("切换到 AT 模式 (AT+CMD_MODE=1)"));
    wt.setCmdMode(1);

    // reboot/reset 实际执行会断连，注释掉
    pauseIfNotAuto(F("数据复位 (AT+RESET=1) - 跳过"));
    // wt.reset();

    pauseIfNotAuto(F("软件重启 (AT+REBOOT=1) - 跳过"));
    // wt.reboot();

    // ================ IO 控制 ================
    pauseIfNotAuto(F("设置 IO0 上拉输入 (AT+SETIO=0,3)"));
    wt.setIO(0, 3);

    pauseIfNotAuto(F("读取 IO0 电平 (AT+GETIO=0)"));
    Serial.print(F("    IO0 = "));
    Serial.println(wt.queryIO(0));

    pauseIfNotAuto(F("设置 IO1 下拉输出0 (AT+SETIO=1,8)"));
    wt.setIO(1, 8);

    pauseIfNotAuto(F("设置 IO2 上拉输出1 (AT+SETIO=2,9)"));
    wt.setIO(2, 9);

    // ================ OTA / 文件管理（仅命令发出，不真做） ================
    pauseIfNotAuto(F("OTA 升级 - 跳过 (AT+OTA=sd0)"));
    // wt.otaUpgrade(LOGO_SD);

    pauseIfNotAuto(F("拷贝/删除文件 - 跳过（不影响测试）"));
    // wt.copyAll(LOGO_SD, LOGO_FLASH);
    // wt.delAll(LOGO_SD);

    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  全部命令演示完成"));
#if TEST_SD_CARD == 0
    Serial.println(F("  (SD 卡场景已跳过)"));
#endif
    Serial.println(F("========================================"));
}

void loop() {
    static uint32_t lastReport = 0;
    if (millis() - lastReport > 5000) {
        lastReport = millis();
        Serial.print(F("[LOOP] BAT="));
        Serial.print(wt.queryBatteryPercent());
        Serial.print(F(" MODE="));
        Serial.print(wt.queryWorkMode());
        Serial.print(F(" DEV="));
        Serial.println(wt.queryCurrentDevice());
    }
}
