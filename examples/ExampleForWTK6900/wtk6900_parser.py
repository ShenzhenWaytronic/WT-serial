#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
WTK6900 语音识别芯片配置生成器

功能：
- 读取 xlsx 文件，解析词条数据
- 生成 WTK6900_Config.h 配置文件

使用方法：
    python wtk6900_parser.py
    或双击 wtk6900_parser.exe
"""

import os
import sys
import subprocess
import re

# 尝试自动安装 openpyxl
try:
    from openpyxl import load_workbook
except ImportError:
    print("[INFO] 正在安装 openpyxl...")
    subprocess.check_call([sys.executable, "-m", "pip", "install", "openpyxl", "-q"])
    from openpyxl import load_workbook


# ========== 处理exe打包后的路径问题 ==========
# PyInstaller打包后，sys.frozen为True，_MEIPASS是临时解压目录
# 需要切换到exe所在目录才能正确读取xlsx和输出文件
if getattr(sys, 'frozen', False):
    # exe打包模式：切换到exe所在目录
    APP_DIR = os.path.dirname(sys.executable)
    os.chdir(APP_DIR)  # 切换工作目录到exe所在目录
    os.environ['PYTHONPATH'] = APP_DIR  # 设置Python路径
else:
    # Python脚本模式
    APP_DIR = os.path.dirname(os.path.abspath(__file__))

# 配置路径
EXAMPLE_DIR = APP_DIR  # exe所在目录即示例目录
# 扫描当前目录下的xlsx文件
XLSX_FILES = [f for f in os.listdir(EXAMPLE_DIR) if f.endswith('.xlsx')]
if len(XLSX_FILES) == 0:
    print("[ERROR] 当前目录下没有找到xlsx文件")
    print(f"[INFO] 搜索目录: {EXAMPLE_DIR}")
    input("按回车键退出...")
    sys.exit(1)
elif len(XLSX_FILES) > 1:
    print("[ERROR] 发现多个xlsx文件，请保留一个:")
    for f in XLSX_FILES:
        print(f"  - {f}")
    input("按回车键退出...")
    sys.exit(1)
XLSX_FILE = os.path.join(EXAMPLE_DIR, XLSX_FILES[0])
OUTPUT_CONFIG_FILE = os.path.join(EXAMPLE_DIR, "WTK6900_Config.h")
OUTPUT_EXAMPLE_FILE = os.path.join(EXAMPLE_DIR, "ExampleForWTK6900.ino")


def parse_hex_string(hex_str):
    """
    解析HEX字符串，如 "0x7E,0x06,0xFF,0x06,0x01,0x00,0x0C,0xEF"
    返回: (长度, [字节列表])
    """
    if not hex_str or not isinstance(hex_str, str):
        return None, []

    # 提取所有十六进制数
    hex_values = re.findall(r'0x([0-9A-Fa-f]{2})', hex_str)
    if not hex_values:
        return None, []

    bytes_list = [int(h, 16) for h in hex_values]
    return len(bytes_list), bytes_list


def format_hex_array(bytes_list, indent=4):
    """格式化字节数组为 C 语言数组字符串"""
    indent_str = " " * indent
    formatted = []
    for i, b in enumerate(bytes_list):
        comma = "," if i < len(bytes_list) - 1 else ""
        formatted.append(f"0x{b:02X}{comma}")
        if (i + 1) % 8 == 0 and i < len(bytes_list) - 1:
            formatted.append("\n" + indent_str)
    return "\n" + indent_str + "\n".join(formatted).replace("\n" + indent_str + "0x", ", 0x")


def to_enum_name(index):
    """将索引转换为枚举名称（直接用数字索引）"""
    return str(index)


def generate_example_code(commands):
    """生成示例代码"""
    lines = []
    lines.append("/**")
    lines.append(" * @brief WTK6900 语音识别芯片示例")
    lines.append(" * 展示语音识别结果接收和主动播报功能")
    lines.append(f" * 自动生成 by wtk6900_parser.py (共 {len(commands)} 条词条)")
    lines.append(" */")
    lines.append("#include <Arduino.h>")
    lines.append("#include \"WTSerial.h\"")
    lines.append("#include \"WTK6900Local.h\"")
    lines.append("")
    lines.append("// 使用软件串口（需要定义引脚）")
    lines.append("#define SOFT_SERIAL_RX 3")
    lines.append("#define SOFT_SERIAL_TX 4")
    lines.append("SoftwareSerialAdapter softwareSerialAdapter(SOFT_SERIAL_RX, SOFT_SERIAL_TX);")
    lines.append("WTK6900Local wtk6900_handle(softwareSerialAdapter);")
    lines.append("")
    lines.append("void setup() {")
    lines.append("    Serial.begin(115200);")
    lines.append("")
    lines.append("    // 初始化 WTK6900（默认波特率 9600）")
    lines.append("    wtk6900_handle.begin(9600);")
    lines.append("")
    lines.append("    Serial.println(\"WTK6900 语音识别模块初始化成功\");")
    lines.append("}")
    lines.append("")
    lines.append("void loop() {")
    lines.append("    // 检查是否有语音识别结果")
    lines.append("    if (wtk6900_handle.available()) {")
    lines.append("        WTK6900_CmdIndex cmd = wtk6900_handle.getResult();")
    lines.append("")
    lines.append("        // 打印识别结果")
    lines.append("        Serial.print(\"识别到命令: \");")
    lines.append("        Serial.println(wtk6900_handle.getCmdName(cmd));")
    lines.append("")
    lines.append("        // 根据不同命令执行相应操作")
    lines.append("        switch (cmd) {")
    for i, cmd in enumerate(commands):
        name = cmd[1].replace("|", "/")
        speak_content = cmd[6] if cmd[6] else name
        lines.append(f"            case WTK6900_CMD_{i}:  // {name}")
        lines.append(f"                Serial.println(\"> {name}\");")
        lines.append("                break;")
    lines.append("        }")
    lines.append("    }")
    lines.append("}")
    lines.append("")
    lines.append("// ==================== 辅助函数 ====================")
    lines.append("")
    lines.append("/**")
    lines.append(" * @brief 主动播报指定内容")
    lines.append(" * @param cmdIndex 命令词索引")
    lines.append(" */")
    lines.append("void speakCommand(WTK6900_CmdIndex cmdIndex) {")
    lines.append("    wtk6900_handle.speak(cmdIndex);")
    lines.append("}")
    lines.append("")
    lines.append("/**")
    lines.append(" * @brief 获取命令词名称")
    lines.append(" * @param cmdIndex 命令词索引")
    lines.append(" * @return 命令词名称字符串")
    lines.append(" */")
    lines.append("const char* getCommandName(WTK6900_CmdIndex cmdIndex) {")
    lines.append("    return wtk6900_handle.getCmdName(cmdIndex);")
    lines.append("}")

    return "\n".join(lines)


def generate_config_header(commands):
    """
    生成配置头文件内容

    commands: [(索引, 词条名, rx_data, rx_len, tx_data, tx_len, 播报内容), ...]
    """
    lines = []
    lines.append("// ============================================================================")
    lines.append("// WTK6900_Config.h")
    lines.append("// 由 wtk6900_parser.py 自动生成")
    lines.append(f"// 原始数据来源: {os.path.basename(XLSX_FILE)}")
    lines.append("// ============================================================================")
    lines.append("")
    lines.append("#ifndef WTK6900_CONFIG_H")
    lines.append("#define WTK6900_CONFIG_H")
    lines.append("")
    lines.append("#include <Arduino.h>")
    lines.append("")
    lines.append("// ==================== 宏定义 ====================")
    lines.append(f"#define WTK6900_BAUD_RATE  9600")
    lines.append(f"#define WTK6900_CMD_COUNT  {len(commands)}  // 命令词总数")
    lines.append("")

    # 生成枚举定义
    lines.append("// ==================== 命令词索引枚举 ====================")
    lines.append("enum WTK6900_CmdIndex {")
    for i, cmd in enumerate(commands):
        lines.append(f"    WTK6900_CMD_{i} = {i},  // {cmd[1].replace('|', '/')}")
    lines.append("};")
    lines.append("")

    lines.append("// ==================== 词条名称 ====================")
    for i, cmd in enumerate(commands):
        name = cmd[1].replace("|", "/")  # 同义词用 / 分隔
        lines.append(f"#define WTK6900_CMD_{i}_NAME  \"{name}\"")
    lines.append("")
    lines.append("// ==================== 识别返回数据(接收比较) ====================")
    lines.append("// 格式: {长度, 数据}")
    lines.append("")
    for i, cmd in enumerate(commands):
        name = cmd[1].replace("|", "/")
        rx_len, rx_data = cmd[2], cmd[3]
        lines.append(f"// {name}")
        data_str = ", ".join([f"0x{b:02X}" for b in rx_data])
        lines.append(f"#define WTK6900_RX_{i}_LEN   {rx_len}")
        lines.append(f"#define WTK6900_RX_{i}_DATA  {data_str}")
        lines.append("")

    lines.append("// ==================== 主动播报数据(发送) ====================")
    lines.append("// 格式: {长度, 数据}")
    lines.append("")
    for i, cmd in enumerate(commands):
        name = cmd[1].replace("|", "/")
        speak_content = cmd[6] if cmd[6] else name
        tx_len, tx_data = cmd[4], cmd[5]
        lines.append(f"// {speak_content}")
        data_str = ", ".join([f"0x{b:02X}" for b in tx_data])
        lines.append(f"#define WTK6900_TX_{i}_LEN   {tx_len}")
        lines.append(f"#define WTK6900_TX_{i}_DATA  {data_str}")
        lines.append("")

    lines.append("// ==================== 数据表(供驱动使用) ====================")
    lines.append("")

    # 生成接收数据表
    lines.append("// 识别返回数据表")
    lines.append("struct Wtk6900RxEntry {")
    lines.append("    uint8_t len;")
    lines.append("    const uint8_t* data;")
    lines.append("};")
    lines.append("")
    lines.append("static const Wtk6900RxEntry WTK6900_RX_TABLE[] = {")
    for i, cmd in enumerate(commands):
        rx_len, rx_data = cmd[2], cmd[3]
        data_str = ", ".join([f"0x{b:02X}" for b in rx_data])
        lines.append(f"    {{{rx_len}, (uint8_t[]){{{data_str}}}}}{',' if i < len(commands) - 1 else ''}")
    lines.append("};")
    lines.append("")

    # 生成发送数据表
    lines.append("// 主动播报数据表")
    lines.append("struct Wtk6900TxEntry {")
    lines.append("    uint8_t len;")
    lines.append("    const uint8_t* data;")
    lines.append("};")
    lines.append("")
    lines.append("static const Wtk6900TxEntry WTK6900_TX_TABLE[] = {")
    for i, cmd in enumerate(commands):
        tx_len, tx_data = cmd[4], cmd[5]
        data_str = ", ".join([f"0x{b:02X}" for b in tx_data])
        lines.append(f"    {{{tx_len}, (uint8_t[]){{{data_str}}}}}{',' if i < len(commands) - 1 else ''}")
    lines.append("};")
    lines.append("")

    lines.append("#endif // WTK6900_CONFIG_H")

    return "\n".join(lines)


def main():
    # exe模式显示工作目录
    if getattr(sys, 'frozen', False):
        print(f"[INFO] 工作目录: {EXAMPLE_DIR}")

    print(f"[INFO] 读取文件: {XLSX_FILE}")

    if not os.path.exists(XLSX_FILE):
        print(f"[ERROR] 文件不存在: {XLSX_FILE}")
        sys.exit(1)

    # 加载工作簿
    wb = load_workbook(XLSX_FILE, data_only=True)
    ws = wb["指令集"]

    commands = []

    # 从第10行开始读取，直到空行
    row = 10
    index = 0
    while True:
        # 读取 C列(词条名), E列(RX数据), G列(TX数据), H列(播报内容)
        c_val = ws.cell(row=row, column=3).value  # C列
        e_val = ws.cell(row=row, column=5).value  # E列
        g_val = ws.cell(row=row, column=7).value  # G列
        h_val = ws.cell(row=row, column=8).value  # H列

        # 如果C列为空，停止读取
        if not c_val:
            break

        # 解析E列数据
        rx_len, rx_data = parse_hex_string(e_val)

        # 解析G列数据
        tx_len, tx_data = parse_hex_string(g_val)

        if rx_len and tx_len:
            commands.append((index, str(c_val), rx_len, rx_data, tx_len, tx_data, str(h_val) if h_val else ""))
            print(f"  [{index:2d}] {c_val}")
            print(f"       RX: {e_val}")
            print(f"       TX: {g_val}")
            if h_val:
                print(f"       TXT: {h_val}")
            index += 1
        else:
            print(f"  [WARN] 跳过无效行 {row}: {c_val}")

        row += 1

    print(f"\n[INFO] 共解析 {len(commands)} 条词条")

    # 生成配置头文件
    config_content = generate_config_header(commands)
    with open(OUTPUT_CONFIG_FILE, "w", encoding="utf-8") as f:
        f.write(config_content)
    print(f"[INFO] 生成配置文件: {OUTPUT_CONFIG_FILE}")

    # 生成示例代码
    example_content = generate_example_code(commands)
    os.makedirs(os.path.dirname(OUTPUT_EXAMPLE_FILE), exist_ok=True)
    with open(OUTPUT_EXAMPLE_FILE, "w", encoding="utf-8") as f:
        f.write(example_content)
    print(f"[INFO] 生成示例代码: {OUTPUT_EXAMPLE_FILE}")

    print("[OK] 完成!")


if __name__ == "__main__":
    main()
