# Arduino 编译下载工具 / Arduino Compile & Upload Tool

使用 Arduino CLI 自动化编译和下载 Arduino 程序。

## 使用方式 / How to Use

```
/arduino
```

## 功能 / Features

### 1. 编译并下载 / Compile & Upload

- 调用 `arduino_init.py` 进行编译和下载
- 自动询问 COM 端口
- 默认使用 `uno` 开发板

### 2. 工作流程 / Workflow

1. **询问 COM 端口** - 提示用户输入要使用的串口号
2. **列出可用端口** - 可选查看当前可用的串口
3. **执行编译下载** - 调用 arduino_init.py 完成编译和上传

## 触发方式 / Trigger

当你说以下关键词时，我会自动执行：

- "arduino 编译"
- "arduino 下载"
- "编译 arduino"
- "上传 arduino"

## 使用示例 / Examples

```
用户: /arduino
助手: 请告诉我要使用哪个 COM 口进行下载？（直接回车使用上次选择的 COM 口）

用户: COM3
助手: 正在使用 COM3 编译下载到 uno 板...
```

## 命令行用法 / Command Line

```bash
# 基本用法
python arduino_init.py --board uno --port COM3 --upload <sketch_path>

# 指定其他开发板
python arduino_init.py --board nano --port COM3 --upload <sketch_path>

# 仅编译不下载
python arduino_init.py --board uno --compile <sketch_path>

# 查看可用端口
python arduino_init.py --list-ports
```

## 支持的开发板 / Supported Boards

- `uno`: Arduino Uno (默认)
- `nano`: Arduino Nano
- `mega2560`: Arduino Mega 2560
- `esp8266_generic`: ESP8266 (Generic)
- `esp8266_nodemcu`: ESP8266 NodeMCU
- `esp32_dev`: ESP32 Dev Module
- `esp32_s3_dev`: ESP32-S3 Dev Module
- `teensy41`: Teensy 4.1

## 注意事项 / Notes

- 首次使用需要运行 `python arduino_init.py --setup` 初始化环境
- 下载前确保开发板已通过 USB 连接
- ESP 系列需要先安装对应的 core
