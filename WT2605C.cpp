/**
 * @file WT2605C.cpp
 * @author Zhou Gang (835825500@qq.com)
 * @brief WT2605C-32N 蓝牙音频模块 AT 指令集驱动实现
 * @version 0.1
 * @date 2026-06-17
 * @copyright Copyright (c) 2026 Waytronic Technology Co., Ltd.
 */
#include "WT2605C.h"

#ifndef ARDUINO
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#endif

char WT2605C::responseBuf_[256] = {0};

// ****************************************
// 内部：发送一行 AT 指令
// ****************************************
void WT2605C::sendLine(const char* line) {
    if (!line) return;
    size_t len = strlen(line);
    rawWrite((const uint8_t*)line, len);
    // AT 指令以 \r\n 结束
    rawWrite((uint8_t)'\r');
    rawWrite((uint8_t)'\n');
}

void WT2605C::sendFmt(const char* fmt, ...) {
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
#ifdef ARDUINO
    vsnprintf(buf, sizeof(buf), fmt, ap);
#else
    vsnprintf(buf, sizeof(buf), fmt, ap);
#endif
    va_end(ap);
    sendLine(buf);
}

// ****************************************
// 内部：接收一行（\r\n 结束）
// ****************************************
bool WT2605C::readLine(char* buf, uint16_t bufSize, unsigned long timeoutMs) {
    if (!buf || bufSize < 2) return false;
    unsigned long start = rawMillis();
    uint16_t idx = 0;
    bool lastWasCR = false;

    while (rawMillis() - start < timeoutMs) {
        if (!rawAvailable()) {
            // 让出 CPU
            continue;
        }
        int c = rawRead();
        if (c < 0) continue;

        if (c == '\r') {
            lastWasCR = true;
            continue;
        }
        if (c == '\n' && lastWasCR) {
            // 完整行结束
            buf[idx] = '\0';
            return idx > 0;
        }
        lastWasCR = false;

        if (idx < bufSize - 1) {
            buf[idx++] = (char)c;
        }
    }

    // 超时
    buf[idx] = '\0';
    return idx > 0;
}

const char* WT2605C::readResponse(unsigned long timeoutMs) {
    responseBuf_[0] = '\0';
    unsigned long start = rawMillis();
    // 多数查询响应是单行（+XXX:value），发送命令后等一行非空响应即可
    // 如果是 OK（无前缀），则返回 "OK"
    // 忽略中间状态行（+PLAY:START 等），最后一个非空行是结果
    char line[128];
    int lineCount = 0;
    while (rawMillis() - start < timeoutMs) {
        if (!readLine(line, sizeof(line), 300)) {
            // 一行都没读到
            if (lineCount == 0) {
                // 整段超时
                return responseBuf_;
            }
            // 已经读到过行了，结束
            return responseBuf_;
        }
        lineCount++;
        // 跳过空行
        if (strlen(line) == 0) continue;
        // 暂存这行（最后非空行作为结果返回）
        strncpy(responseBuf_, line, sizeof(responseBuf_) - 1);
        responseBuf_[sizeof(responseBuf_) - 1] = '\0';
        // OK 立即返回
        if (strcmp(line, "OK") == 0) {
            return responseBuf_;
        }
    }
    return responseBuf_;
}

// ****************************************
// 1. 播放控制
// ****************************************
void WT2605C::playByIndex(const char* logo, uint16_t index) {
    sendFmt("AT+PLAY=%s,%u", logo, (unsigned)index);
}

void WT2605C::playByName(const char* logo, const char* name) {
    sendFmt("AT+SPLAY=%s,%s", logo, name);
}

void WT2605C::playByPath(const char* logo, const char* path, const char* name) {
    sendFmt("AT+SPLAY=%s,%s,%s", logo, path, name);
}

void WT2605C::playByFolderIndex(const char* logo, const char* path, uint16_t index) {
    sendFmt("AT+FPLAY=%s,%s,%u", logo, path, (unsigned)index);
}

void WT2605C::playPause() { sendLine("AT+PP"); }
void WT2605C::stop() { sendLine("AT+STOP"); }
void WT2605C::next() { sendLine("AT+NEXT"); }
void WT2605C::prev() { sendLine("AT+PREV"); }

void WT2605C::setVolume(uint8_t value) {
    if (value > 31) value = 31;
    sendFmt("AT+VOL=%u", (unsigned)value);
}

void WT2605C::volumeUp() { sendLine("AT+VOLUP"); }
void WT2605C::volumeDown() { sendLine("AT+VOLDOWN"); }

int8_t WT2605C::queryVolume() {
    sendLine("AT+VOL?");
    const char* resp = readResponse(1000);
    if (!resp) return -1;
    // 响应: +VOL:31
    if (strncmp(resp, "+VOL:", 5) == 0) {
        int v = atoi(resp + 5);
        if (v >= 0 && v <= 31) return (int8_t)v;
    }
    return -1;
}

void WT2605C::setRepeatMode(uint8_t mode) {
    sendFmt("AT+REPEATMODE=%u", (unsigned)mode);
}

void WT2605C::stepInPlay(const char* logo, uint16_t index) {
    sendFmt("AT+STEPINPLAY=%s,%u", logo, (unsigned)index);
}

void WT2605C::groupPlay(const char* logo, const char* const* names, uint8_t count) {
    char buf[128];
    strncpy(buf, "AT+GROUPPLAY=", sizeof(buf) - 1);
    size_t pos = strlen(buf);
    snprintf(buf + pos, sizeof(buf) - pos, "%s", logo);
    for (uint8_t i = 0; i < count && i < 5; i++) {
        pos = strlen(buf);
        snprintf(buf + pos, sizeof(buf) - pos, ",%s", names[i]);
    }
    sendLine(buf);
}

// ****************************************
// 2. 时间/盘符查询
// ****************************************
int32_t WT2605C::queryTotalTime() {
    sendLine("AT+TOTALTIME?");
    const char* resp = readResponse(1000);
    if (!resp) return -1;
    if (strncmp(resp, "+TOTALTIME:", 11) == 0) {
        return (int32_t)atol(resp + 11);
    }
    return -1;
}

int32_t WT2605C::queryCurrentTime() {
    sendLine("AT+CURTIME?");
    const char* resp = readResponse(1000);
    if (!resp) return -1;
    if (strncmp(resp, "+CURTIME:", 9) == 0) {
        return (int32_t)atol(resp + 9);
    }
    return -1;
}

void WT2605C::changeDevice() { sendLine("AT+CHANGE_DEV"); }

const char* WT2605C::queryCurrentDevice() {
    sendLine("AT+CHANGE_DEV?");
    return readResponse(1000);
}

const char* WT2605C::queryAllDevices() {
    sendLine("AT+GETALLDEV?");
    return readResponse(1000);
}

void WT2605C::toggleWorkMode() { sendLine("AT+CHMODE"); }

void WT2605C::setWorkMode(uint8_t mode) {
    sendFmt("AT+CHMODE=%u", (unsigned)mode);
}

uint8_t WT2605C::queryWorkMode() {
    sendLine("AT+CHMODE?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    if (strncmp(resp, "+CHMODE:", 8) == 0) {
        return (uint8_t)atoi(resp + 8);
    }
    return 0;
}

void WT2605C::setBusy(uint8_t value) {
    sendFmt("AT+BUSY=%u", (unsigned)value);
}

int8_t WT2605C::queryBusy() {
    sendLine("AT+BUSY?");
    const char* resp = readResponse(1000);
    if (!resp) return -1;
    if (strncmp(resp, "+BUSY:", 6) == 0) {
        return (int8_t)atoi(resp + 6);
    }
    return -1;
}

// ****************************************
// 3. IO 控制
// ****************************************
void WT2605C::setIO(uint8_t index, uint8_t value) {
    sendFmt("AT+SETIO=%u,%u", (unsigned)index, (unsigned)value);
}

int8_t WT2605C::queryIO(uint8_t index) {
    sendFmt("AT+GETIO=%u", (unsigned)index);
    const char* resp = readResponse(1000);
    if (!resp) return -1;
    return (int8_t)atoi(resp);
}

// ****************************************
// 4. 状态/版本/电源
// ****************************************
int8_t WT2605C::queryBatteryPercent() {
    sendLine("AT+VBATPCT?");
    const char* resp = readResponse(1000);
    if (!resp) return -1;
    return (int8_t)atoi(resp);
}

const char* WT2605C::queryFirmwareVersion() {
    sendLine("AT+GVER?");
    return readResponse(1000);
}

void WT2605C::powerOff() { sendLine("AT+POWEROFF"); }

void WT2605C::otaUpgrade(const char* logo) {
    sendFmt("AT+OTA=%s", logo);
}

// ****************************************
// 5. 文件管理
// ****************************************
void WT2605C::copyAll(const char* slogo, const char* dogo) {
    sendFmt("AT+COPY=%s,%s", slogo, dogo);
}

void WT2605C::copyType(const char* slogo, const char* dlogo, char type) {
    sendFmt("AT+COPYTYPE=%s,%s,%c", slogo, dlogo, type);
}

void WT2605C::copyDel(const char* slogo, const char* dlogo, char type) {
    sendFmt("AT+COPYDEL=%s,%s,%c", slogo, dlogo, type);
}

void WT2605C::copyAuto(const char* slogo, const char* dlogo, char type1, char type2) {
    sendFmt("AT+COPYAUTO=%s,%s,%c,%c", slogo, dlogo, type1, type2);
}

void WT2605C::copyOne(const char* slogo, const char* dlogo, const char* name) {
    sendFmt("AT+COPYONE=%s,%s,%s", slogo, dlogo, name);
}

void WT2605C::delOne(const char* logo, const char* name) {
    sendFmt("AT+DELONE=%s,%s", logo, name);
}

void WT2605C::delType(const char* logo, char type) {
    sendFmt("AT+DELTYPE=%s,%c", logo, type);
}

void WT2605C::delAll(const char* logo) {
    sendFmt("AT+DELALL=%s", logo);
}

void WT2605C::readNameList(const char* logo, char ch) {
    sendFmt("AT+READNAMELIST=%s,%c", logo, ch);
}

void WT2605C::readFileInfo(const char* logo, const char* name) {
    sendFmt("AT+READFILEINFO=%s,%s", logo, name);
}

void WT2605C::readFile(const char* logo, const char* name, uint32_t saddr, uint16_t len) {
    sendFmt("AT+READFILE=%s,%s,%lu,%u", logo, name, (unsigned long)saddr, (unsigned)len);
}

void WT2605C::fileCreate(const char* logo, const char* name, uint8_t mode) {
    sendFmt("AT+FILE=%s,%s,%u", logo, name, (unsigned)mode);
}

void WT2605C::fileWriteEnable() { sendLine("AT+WRITEFILE"); }
void WT2605C::fileWriteEnd() { sendLine("AT+ENDFILE"); }

void WT2605C::fileSetTimeout(uint16_t timeoutMs) {
    sendFmt("AT+FILETIMEOUT=%u", (unsigned)timeoutMs);
}

// ****************************************
// 6. 系统命令
// ****************************************
const char* WT2605C::queryStatus() {
    sendLine("AT+GETSTA?");
    return readResponse(1000);
}

void WT2605C::setBaudRate(uint32_t baud) {
    sendFmt("AT+BAUD=%lu", (unsigned long)baud);
}

uint32_t WT2605C::queryBaudRate() {
    sendLine("AT+BAUD?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (uint32_t)atol(resp);
}

void WT2605C::reboot() { sendLine("AT+REBOOT=1"); }
void WT2605C::reset() { sendLine("AT+RESET=1"); }

const char* WT2605C::querySpace(const char* logo) {
    sendFmt("AT+SPACE=%s", logo);
    return readResponse(1000);
}

int32_t WT2605C::queryTotalMusic(const char* logo) {
    sendFmt("AT+TOTALNUM_MUSIC=%s", logo);
    const char* resp = readResponse(1000);
    if (!resp) return -1;
    return (int32_t)atol(resp);
}

void WT2605C::setCmdMode(uint8_t mode) {
    sendFmt("AT+CMD_MODE=%u", (unsigned)mode);
}

void WT2605C::formatLogo(const char* logo) {
    sendFmt("AT+FORMAT_LOGO=%s", logo);
}

// ****************************************
// 7. 音频蓝牙指令
// ****************************************
void WT2605C::edrOn() { sendLine("AT+EDRON"); }
void WT2605C::edrOff() { sendLine("AT+EDROFF"); }

uint8_t WT2605C::queryEdrState() {
    sendLine("AT+EDRSTA?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (uint8_t)strtoul(resp, NULL, 16);
}

void WT2605C::setEdrAddr(const char* bdaddr) {
    sendFmt("AT+EDRADDR=%s", bdaddr);
}

const char* WT2605C::queryEdrAddr() {
    sendLine("AT+EDRADDR?");
    return readResponse(1000);
}

void WT2605C::setEdrName(const char* name) {
    sendFmt("AT+EDRNAME=%s", name);
}

const char* WT2605C::queryEdrName() {
    sendLine("AT+EDRNAME?");
    return readResponse(1000);
}

void WT2605C::setComplete(uint8_t value) {
    sendFmt("AT+COMPLETE=%u", (unsigned)value);
}

void WT2605C::setEdrTxPower(uint8_t level) {
    sendFmt("AT+EDRTXPOWER=%u", (unsigned)level);
}

void WT2605C::edrDisconnect() { sendLine("AT+EDRCONNOFF=0"); }
void WT2605C::edrConnInfoClear() { sendLine("AT+EDRCONNINFO_CLEAR=0"); }

uint8_t WT2605C::queryEdrConnState() {
    sendLine("AT+EDRCONNSTA?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (uint8_t)strtoul(resp, NULL, 16);
}

void WT2605C::phoneAnswer(uint8_t value) {
    sendFmt("AT+PHONEINCOME=%u", (unsigned)value);
}

void WT2605C::phoneShowNumber(uint8_t value) {
    sendFmt("AT+PNUMBER=%u", (unsigned)value);
}

void WT2605C::phoneCallLast() { sendLine("AT+CALLLASTON"); }

void WT2605C::setAutoAnswer(uint8_t value) {
    sendFmt("AT+AUTOANSWER=%u", (unsigned)value);
}

void WT2605C::setFF(uint8_t step) { sendFmt("AT+FF=%u", (unsigned)step); }
void WT2605C::setFR(uint8_t step) { sendFmt("AT+FR=%u", (unsigned)step); }

const char* WT2605C::queryMusicName() {
    sendLine("AT+MUSICNAME?");
    return readResponse(1000);
}

int32_t WT2605C::queryMusicTotalTime() {
    sendLine("AT+TOTALTIME?");
    const char* resp = readResponse(1000);
    if (!resp) return -1;
    return (int32_t)atol(resp);
}

void WT2605C::setTelNo(uint8_t sta) {
    sendFmt("AT+TELNO=%u", (unsigned)sta);
}

void WT2605C::setLRC(uint8_t sta) {
    sendFmt("AT+LRC=%u", (unsigned)sta);
}

// ****************************************
// 8. 数据蓝牙指令
// ****************************************
void WT2605C::bleOn() { sendLine("AT+BLEON"); }
void WT2605C::bleOff() { sendLine("AT+BLEOFF"); }

const char* WT2605C::queryBleAddr() {
    sendLine("AT+BLEADDR?");
    return readResponse(1000);
}

void WT2605C::setBleName(const char* name) {
    sendFmt("AT+BLENAME=%s", name);
}

const char* WT2605C::queryBleName() {
    sendLine("AT+BLENAME?");
    return readResponse(1000);
}

void WT2605C::setBleMode(uint8_t mode) {
    sendFmt("AT+BLEMODE=%u", (unsigned)mode);
}

uint8_t WT2605C::queryBleMode() {
    sendLine("AT+BLEMODE?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (uint8_t)atoi(resp);
}

void WT2605C::setBleTxPower(uint8_t level) {
    sendFmt("AT+BLETXPOWER=%u", (unsigned)level);
}

void WT2605C::bleDisconnect(uint8_t cid) {
    sendFmt("AT+BLECONNOFF=%u", (unsigned)cid);
}

void WT2605C::bleConnByName(uint8_t nameLen, const char* name) {
    sendFmt("AT+CONN_NAME=%u,%s", (unsigned)nameLen, name);
}

void WT2605C::bleConnByAddr(const char* bdaddr) {
    sendFmt("AT+CONN=%s", bdaddr);
}

void WT2605C::bleCancelConn() { sendLine("AT+CONN_CANNEL"); }

const char* WT2605C::queryBleState() {
    sendLine("AT+BLESTA?");
    return readResponse(1000);
}

void WT2605C::attSend(const char* data) {
    sendFmt("AT+ATTSEND=%s", data);
}

void WT2605C::attQuery() { sendLine("AT+ATTSEND?"); }

void WT2605C::setAdvEnable(uint8_t adv) {
    sendFmt("AT+ADV=%u", (unsigned)adv);
}

uint8_t WT2605C::queryAdvEnable() {
    sendLine("AT+ADV?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (uint8_t)atoi(resp);
}

void WT2605C::setAdvParam(uint16_t advInterval) {
    sendFmt("AT+ADVPARAM=%u", (unsigned)advInterval);
}

uint16_t WT2605C::queryAdvParam() {
    sendLine("AT+ADVPARAM?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (uint16_t)atoi(resp);
}

void WT2605C::setAdvData(const char* data) {
    sendFmt("AT+ADVDATA=%s", data);
}

const char* WT2605C::queryAdvData() {
    sendLine("AT+ADVDATA?");
    return readResponse(1000);
}

void WT2605C::setSrData(const char* data) {
    sendFmt("AT+SRDATA=%s", data);
}

const char* WT2605C::querySrData() {
    sendLine("AT+SRDATA?");
    return readResponse(1000);
}

void WT2605C::setConnParam(uint16_t intMin, uint16_t intMax, uint16_t latency, uint16_t timeout) {
    sendFmt("AT+CONNIPARAM=%u,%u,%u,%u",
            (unsigned)intMin, (unsigned)intMax, (unsigned)latency, (unsigned)timeout);
}

void WT2605C::setScanParam(uint16_t interval, uint16_t window) {
    sendFmt("AT+SCAN_PARAM=%u,%u", (unsigned)interval, (unsigned)window);
}

void WT2605C::scanByName(int8_t rssi, uint8_t nameLen, const char* name) {
    sendFmt("AT+SCAN_EN_NAME=%d,%u,%s", (int)rssi, (unsigned)nameLen, name);
}

void WT2605C::scanByUuid(int8_t rssi, const char* uuid) {
    sendFmt("AT+SCAN_EN_UUID=%d,%s", (int)rssi, uuid);
}

void WT2605C::setScanEnable(uint8_t en) {
    sendFmt("AT+SCAN_ENABLE=%u", (unsigned)en);
}

uint8_t WT2605C::queryScanEnable() {
    sendLine("AT+SCAN_ENABLE?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (uint8_t)atoi(resp);
}

void WT2605C::enableCcc(const char* attHandle, uint8_t typ) {
    sendFmt("AT+ENABLE_CCC=%s,%u", attHandle, (unsigned)typ);
}

void WT2605C::attRead(const char* attHandle, uint8_t typ) {
    sendFmt("AT+ATT_READ=%s,%u", attHandle, (unsigned)typ);
}

void WT2605C::attWrite(const char* attHandle, const char* data) {
    sendFmt("AT+ATT_WRITE=%s,%s", attHandle, data);
}

void WT2605C::attWriteNoRsp(const char* attHandle, const char* data) {
    sendFmt("AT+ATT_WRITE_NO_RSP=%s,%s", attHandle, data);
}

void WT2605C::setPassword(const char* newPassword) {
    sendFmt("AT+PASSWORD=%s", newPassword);
}

const char* WT2605C::queryPassword() {
    sendLine("AT+PASSWORD?");
    return readResponse(1000);
}

void WT2605C::setMtu(uint16_t data) {
    sendFmt("AT+MTU=%u", (unsigned)data);
}

uint16_t WT2605C::queryMtu() {
    sendLine("AT+MTU?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (uint16_t)atoi(resp);
}

void WT2605C::askMtu(uint8_t ch) {
    sendFmt("AT+ASK_MTU=%u", (unsigned)ch);
}

const char* WT2605C::queryUuid() {
    sendLine("AT+UUID?");
    return readResponse(1000);
}

const char* WT2605C::queryDtuState() {
    sendLine("AT+DTUSTA?");
    return readResponse(1000);
}

void WT2605C::setPowerUpDtu(uint8_t en) {
    sendFmt("AT+POWERUP_DTU=%u", (unsigned)en);
}

int8_t WT2605C::queryRssi() {
    sendLine("AT+RSSI?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (int8_t)atoi(resp);
}

void WT2605C::setDtuMode(uint8_t en) {
    sendFmt("AT+DTUMODE=%u", (unsigned)en);
}

// ****************************************
// 9. 语音控制指令
// ****************************************
void WT2605C::asrOn() { sendLine("AT+ASRON"); }
void WT2605C::asrOff() { sendLine("AT+ASROFF"); }

void WT2605C::setAsrMusic(uint8_t on) {
    sendFmt("AT+ASRMUSIC=%u", (unsigned)on);
}

void WT2605C::setAsrMode(uint8_t mode) {
    sendFmt("AT+ASRMODE=%u", (unsigned)mode);
}

void WT2605C::setExitTime(uint16_t time100ms) {
    sendFmt("AT+EXITTIME=%u", (unsigned)time100ms);
}

uint16_t WT2605C::queryExitTime() {
    sendLine("AT+EXITTIME?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (uint16_t)atoi(resp);
}

void WT2605C::setVptCmdBuf(uint8_t saddr, const int8_t* data, uint8_t count) {
    char buf[160];
    size_t pos = 0;
    pos += (size_t)snprintf(buf + pos, sizeof(buf) - pos, "AT+VPT_CMD_BUF=%u", (unsigned)saddr);
    for (uint8_t i = 0; i < count && i < 32; i++) {
        pos += (size_t)snprintf(buf + pos, sizeof(buf) - pos, ",%d", (int)data[i]);
    }
    sendLine(buf);
}

const char* WT2605C::queryVptCmdBuf() {
    sendLine("AT+VPT_CMD_BUF?");
    return readResponse(1000);
}

uint8_t WT2605C::queryAsrState() {
    sendLine("AT+ASRSTA?");
    const char* resp = readResponse(1000);
    if (!resp) return 0;
    return (uint8_t)atoi(resp);
}
