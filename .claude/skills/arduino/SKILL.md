---
name: arduino
description: |
  Arduino 编译下载工具！当你看到以下关键词时，务必使用此 skill：
  - "arduino 编译"
  - "arduino 下载"
  - "编译 arduino"
  - "上传 arduino"
  - "/arduino"

  功能：调用 arduino_init.py 编译和上传 Arduino 程序，自动列出可用 COM 端口供用户选择。
---

# Arduino 编译下载

使用 `arduino_init.py` 对 Arduino sketch 进行编译和上传。

## 工作流程

### 1. 自动列出可用端口

当 skill 被调用时，**立即执行**以下命令列出可用端口：

```bash
cd arduino-tool && python arduino_init.py --list-ports
```

然后用表格形式展示给用户：

```
可用端口：
| 端口  | 说明     |
| COM3  | USB 串口  |
| COM29 | USB 串口  |
```

然后询问：
```
请选择要使用的 COM 端口（输入端口号，如 COM3）：
```

### 2. 询问 Sketch 路径

```
请告诉我要编译/下载哪个 sketch？
（例如：examples/ExampleForWT3000T 或 examples/ExampleForWT2003H）
```

### 3. 询问开发板类型（可选）

如果用户未指定，默认使用 `uno`。

可选列表：`uno`、`nano`、`mega2560`、`esp8266_nodemcu`、`esp32_dev` 等

### 4. 执行编译或下载

**仅编译（不下载）：**
```bash
cd arduino-tool && python arduino_init.py --board {board} --compile {sketch_path}
```

**编译并下载：**
```bash
cd arduino-tool && python arduino_init.py --board {board} --port {com_port} --upload {sketch_path}
```

### 5. 显示结果

- 如果编译成功，显示「编译成功！✅」
- 如果下载成功，显示「下载成功！✅」
- 如果有错误，解析并显示错误信息（文件名和行号）

## 支持的开发板

| ID | 说明 |
|----|------|
| `uno` | Arduino Uno（默认）|
| `nano` | Arduino Nano |
| `mega2560` | Arduino Mega 2560 |
| `esp8266_nodemcu` | ESP8266 NodeMCU |
| `esp32_dev` | ESP32 Dev Module |
| `esp32_s3_dev` | ESP32-S3 Dev Module |
| `teensy41` | Teensy 4.1 |

## 工具路径

- 工具目录：`arduino-tool/`
- 主脚本：`arduino-tool/arduino_init.py`

## 示例对话

**助手**: 正在列出可用端口...
  ```
  可用端口：
  | 端口  | 说明     |
  | COM3  | USB 串口  |
  | COM29 | USB 串口  |
  ```
  请选择要使用的 COM 端口（输入端口号，如 COM3）：

**用户**: COM3
**助手**: 请告诉我要编译/下载哪个 sketch？
（例如：examples/ExampleForWT3000T 或 examples/ExampleForWT2003H）

**用户**: examples/ExampleForWT2003H
**助手**: 正在使用 COM3 编译下载到 uno 板...
  [执行命令]
  ✅ 编译成功！
  ✅ 下载成功！
