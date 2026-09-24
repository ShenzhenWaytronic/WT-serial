# Arduino 工具

Arduino CLI 自动化部署工具 - 自动安装 Arduino CLI、编译和上传 Sketch。

## 功能特性

- 自动下载和安装 Arduino CLI
- 管理开发板（Board）安装与配置
- 管理库（Library）的安装
- 编译和上传 Arduino Sketch
- 串口检测和管理
- 错误信息解析（显示问题文件和行号）

## 安装

### 1. 安装 Python 依赖

```bash
cd arduino-tool
pip install -r requirements.txt
```

### 2. (可选) 添加到系统 PATH

将 `arduino-tool` 目录添加到系统 PATH，即可在任意位置运行工具。

## 快速开始

### 步骤 1：部署环境

首次使用需要部署 Arduino 编译环境：

```bash
python arduino_init.py --setup
```

这将：
1. 下载并安装 Arduino CLI
2. 初始化配置
3. 更新开发板和库索引

### 步骤 2：安装开发板

安装需要的开发板平台：

```bash
# 安装 Arduino AVR（Uno、Nano 等）
arduino-cli core install arduino:avr

# 安装 ESP8266
arduino-cli core install esp8266:esp8266

# 安装 ESP32
arduino-cli core install esp32:esp32
```

### 步骤 3：安装库

将库复制到 Arduino 库目录：

```bash
# WTSerial 库（Windows）
python -c "import shutil, os; \
  src='d:/Desktop/GITEE/wtserial'; \
  dst='C:/Users/Administrator/Documents/Arduino/libraries/WTSerial'; \
  os.makedirs(dst, exist_ok=True); \
  [shutil.copy(f'{src}/{f}', f'{dst}/{f}') for f in \
   ['WTSerial.h','WTSerial.cpp','WT2003H.h','WT2003H.cpp','WT3000T.h','WT3000T.cpp','keywords.txt']]"
```

### 步骤 4：查看可用串口

```bash
python arduino_init.py --list-ports
```

输出：
```
可用串口:
------------------------------------------------------------
  COM3: USB 串行设备 (COM3)
  COM29: USB 串行设备 (COM29)
------------------------------------------------------------
```

### 步骤 5：编译

```bash
# 使用开发板 ID
python arduino_init.py --board uno --compile ./sketch

# 使用完整 FQBN
python arduino_init.py --board-fqbn arduino:avr:uno --compile ./sketch

# 详细输出
python arduino_init.py --board uno --compile ./sketch --verbose
```

### 步骤 6：上传

```bash
# 指定端口
python arduino_init.py --board uno --port COM29 --upload ./sketch

# 自动检测端口
python arduino_init.py --board uno --upload ./sketch
```

## 命令参考

### 列表命令

| 命令 | 说明 |
|------|------|
| `--list-ports` | 列出可用串口 |
| `--list-boards` | 列出已安装的开发板 |
| `--list-supported-boards` | 列出配置文件支持的所有开发板 |

### 编译命令

| 命令 | 说明 |
|------|------|
| `-b, --board <ID>` | 配置文件中的开发板 ID（如 uno、nano） |
| `--board-fqbn <FQBN>` | 开发板全限定名称 |
| `--compile` | 仅编译 Sketch |
| `--upload` | 编译并上传到开发板 |
| `-p, --port <PORT>` | 串口端口（上传时必需） |
| `-v, --verbose` | 详细输出 |
| `--show-warnings` | 显示编译警告 |

## 支持的开发板

```
uno: Arduino Uno (arduino:avr:uno)
nano: Arduino Nano (arduino:avr:nano)
mega2560: Arduino Mega 2560 (arduino:avr:mega)
esp8266_generic: ESP8266 (Generic) (esp8266:esp8266:generic)
esp8266_nodemcu: ESP8266 NodeMCU (esp8266:esp8266:nodemcu)
esp32_dev: ESP32 Dev Module (esp32:esp32:esp32)
esp32_s3_dev: ESP32-S3 Dev Module (esp32:esp32:esp32s3)
teensy41: Teensy 4.1 (teensy:avr:teensy41)
```

编辑 `boards_config.json` 可添加更多开发板。

## 错误输出

编译失败时，会显示格式化的错误信息：

```
============================================================
编译问题:
============================================================
1. [ERROR] sketch\MySketch.ino:10:3
   expected ';' before 'delay'

2. [WARN] sketch\MySketch.ino:15:2
   this statement may fall through [-Werror=implicit-fallthrough=]
```

## 目录结构

```
arduino-tool/
├── arduino_init.py      # 主脚本
├── boards_config.json   # 开发板配置文件
├── requirements.txt     # Python 依赖
├── README.md            # 英文文档
└── README_CN.md         # 中文文档
```

## 工作流程示例

```bash
# 1. 部署环境
python arduino_init.py --setup

# 2. 查看可用串口
python arduino_init.py --list-ports

# 3. 安装开发板（如未安装）
arduino-cli core install arduino:avr

# 4. 安装 WTSerial 库
python -c "import shutil, os; \
  os.makedirs('C:/Users/Admin/Documents/Arduino/libraries/WTSerial', exist_ok=True); \
  [shutil.copy(f'../../{f}', f'libraries/WTSerial/{f}') for f in \
   ['WTSerial.h','WTSerial.cpp','WT2003H.h','WT2003H.cpp','WT3000T.h','WT3000T.cpp']]"

# 5. 编译并上传
python arduino_init.py --board uno --port COM29 --upload ../examples/ReceiveTest
```

## 常见问题

### Q: 找不到 arduino-cli

A: 请先运行 `python arduino_init.py --setup` 部署环境。

### Q: 端口不存在

A: 使用 `--list-ports` 查看可用端口，或使用 `--port` 指定正确端口。

### Q: 编译速度慢

A: 首次编译需要下载编译器，可能需要几分钟。后续编译会使用缓存。

### Q: 找不到库

A: 将库安装到 Arduino 库目录：
`C:\Users\<用户名>\Documents\Arduino\libraries\`

### Q: 添加自定义开发板

A: 编辑 `boards_config.json` 添加开发板配置。

## 技术说明

本工具使用 [Arduino CLI](https://github.com/arduino/arduino-cli) 进行编译和上传。

- 官方网站：https://www.arduino.cc/pro/cli
- GitHub：https://github.com/arduino/arduino-cli
- 文档：https://arduino.github.io/arduino-cli/latest/
