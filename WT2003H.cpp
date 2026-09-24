#include "WT2003H.h"

// 播放控制方法
void WT2003H::pause()
{
    uint8_t command = WT2003H_PAUSE;
    send(&command, 1);
}

void WT2003H::stop()
{
    uint8_t command = WT2003H_STOP;
    send(&command, 1);
}


void WT2003H::next()
{
    uint8_t command = WT2003H_NEXT;
    send(&command, 1);
}

void WT2003H::prev()
{
    uint8_t command = WT2003H_PREV;
    send(&command, 1);
}

// 索引播放
void WT2003H::playFileByIndexNumber(unsigned int fileNumber)
{
    uint8_t command[3];
    command[0] = WT2003H_IDX_PLAY;
    command[1] = (uint8_t)((fileNumber >> 8) & 0xFF);
    command[2] = (uint8_t)(fileNumber & 0xFF);
    send(command, sizeof(command));
}

// 文件名播放
void WT2003H::playFileName(String fileName)
{
    String cmd            = String(char(WT2003H_NAME_PLAY));
    const size_t data_len = cmd.length() + fileName.length();
    uint8_t* send_data    = (uint8_t*)malloc(data_len);

    if (send_data == nullptr)
    {
        return;
    }

    memcpy(send_data, cmd.c_str(), cmd.length());
    memcpy(send_data + cmd.length(), fileName.c_str(), fileName.length());

    send(send_data, data_len);
    free(send_data);
}

// 音量控制方法
void WT2003H::setVolume(byte volumeFrom0To30)
{
    uint8_t command[2] = {WT2003H_VOLSET, volumeFrom0To30};
    send(command, sizeof(command));
}

// 播放模式控制
void WT2003H::setLoopMode(byte loopMode)
{
    uint8_t command[2] = {WT2003H_PLAYMODE, loopMode};
    send(command, sizeof(command));
}

void WT2003H::setMode(byte mode)
{
    // 确保模式值在有效范围内
    if (mode > 0x01)
    {
        mode = 0x00; // 默认为PWM模式
    }

    uint8_t command[2] = {WT2003H_SPKCHANEL, mode};
    send(command, sizeof(command));
}
