#!/usr/bin/env python3
"""
WT2003H M09 PC Tool
PC host software for controlling WT2003H M09 speaker module via serial port.
Protocol: 7E | Length | Cmd | [Params] | Checksum | EF
"""

import sys
import os
import queue
from PyQt5.QtWidgets import (
    QApplication, QMainWindow, QWidget, QGroupBox, QLabel,
    QComboBox, QPushButton, QSlider, QRadioButton, QTextEdit,
    QSpinBox, QLineEdit, QHBoxLayout, QVBoxLayout, QGridLayout,
    QStatusBar, QMessageBox, QSizePolicy
)
from PyQt5.QtCore import (
    Qt, QObject, QThread, QTimer, pyqtSignal, pyqtSlot
)
from PyQt5.QtGui import QFont, QTextCursor, QIcon
import serial
import serial.tools.list_ports

# === Constants ===

FRAME_START = 0x7E
FRAME_END   = 0xEF

CMD_PLAY_INDEX   = 0xA0
CMD_PLAY_FILE    = 0xA1
CMD_PAUSE        = 0xAA
CMD_STOP         = 0xAB
CMD_NEXT         = 0xAC
CMD_PREV         = 0xAD
CMD_VOLUME       = 0xAE
CMD_PLAY_MODE    = 0xAF
CMD_QUERY_VER    = 0xC0
CMD_QUERY_VOL    = 0xC1
CMD_QUERY_STATUS = 0xC2

BAUD_RATES = [4800, 9600, 14400, 19200, 38400, 57600,
              115200, 230400, 460800, 921600]

STATUS_LABELS = {0x01: "播放中", 0x02: "已停止", 0x03: "已暂停"}

# === Protocol Helpers ===

def build_frame(cmd, params=b''):
    data = bytes([cmd]) + bytes(params)
    frame_len = len(data) + 2
    checksum = (frame_len + sum(data)) & 0xFF
    return bytes([FRAME_START, frame_len]) + data + bytes([checksum, FRAME_END])

def format_hex(data):
    return ' '.join(f'{b:02X}' for b in data)

# === Serial Worker (Background Thread) ===

class SerialWorker(QObject):
    command_sent      = pyqtSignal(bytes)
    response_received = pyqtSignal(int, bytes)
    error_occurred    = pyqtSignal(str)
    connection_changed = pyqtSignal(bool)

    def __init__(self):
        super().__init__()
        self._serial = None
        self._send_queue = queue.Queue()
        self._rx_buffer = bytearray()
        self._parse_state = 'WAIT_START'
        self._frame_length = 0
        self._data_bytes_needed = 0
        self._data_buffer = bytearray()
        self._frame_data = bytearray()
        self._checksum = 0    # accumulator, matches C++ logic

        self._timer = QTimer()
        self._timer.setInterval(20)
        self._timer.timeout.connect(self._poll)

    @pyqtSlot(str, int)
    def connect_serial(self, port, baud):
        try:
            self._serial = serial.Serial(
                port=port, baudrate=baud, bytesize=8,
                parity='N', stopbits=1, timeout=0.05, write_timeout=0.5
            )
            self._serial.reset_input_buffer()
            self._serial.reset_output_buffer()
            self._parse_state = 'WAIT_START'
            self._rx_buffer.clear()
            self._timer.start()
            self.connection_changed.emit(True)
        except Exception as e:
            self.error_occurred.emit(f"连接失败: {e}")
            self.connection_changed.emit(False)

    @pyqtSlot()
    def disconnect_serial(self):
        self._timer.stop()
        if self._serial and self._serial.is_open:
            try:
                self._serial.close()
            except Exception:
                pass
        self._serial = None
        self.connection_changed.emit(False)

    @pyqtSlot(bytes)
    def send_command(self, frame):
        self._send_queue.put(frame)

    def _poll(self):
        if not self._serial or not self._serial.is_open:
            return

        while not self._send_queue.empty():
            try:
                frame = self._send_queue.get_nowait()
                self._serial.write(frame)
                self._serial.flush()
                self.command_sent.emit(frame)
            except serial.SerialTimeoutException:
                self.error_occurred.emit("写入超时")
            except serial.SerialException as e:
                self.error_occurred.emit(f"串口错误: {e}")
                self.disconnect_serial()
                return

        try:
            waiting = self._serial.in_waiting
            if waiting > 0:
                chunk = self._serial.read(min(waiting, 256))
                self._rx_buffer.extend(chunk)
                self._parse_buffer()
        except serial.SerialException as e:
            self.error_occurred.emit(f"读取错误: {e}")
            self.disconnect_serial()

    def _parse_buffer(self):
        while len(self._rx_buffer) > 0:
            b = self._rx_buffer[0]

            if self._parse_state == 'WAIT_START':
                if b == FRAME_START:
                    self._parse_state = 'WAIT_LENGTH'
                    self._frame_data = bytearray([FRAME_START])
                self._rx_buffer = self._rx_buffer[1:]

            elif self._parse_state == 'WAIT_LENGTH':
                if b < 2:
                    self._parse_state = 'WAIT_START'
                    self._rx_buffer = self._rx_buffer[1:]
                    continue
                self._frame_length = b
                self._data_bytes_needed = self._frame_length - 2
                self._parse_state = 'WAIT_DATA'
                self._frame_data.append(b)
                self._data_buffer = bytearray()
                self._checksum = self._frame_length
                self._rx_buffer = self._rx_buffer[1:]

            elif self._parse_state == 'WAIT_DATA':
                self._data_buffer.append(b)
                self._frame_data.append(b)
                self._checksum += b
                self._rx_buffer = self._rx_buffer[1:]
                if len(self._data_buffer) >= self._data_bytes_needed:
                    self._parse_state = 'WAIT_CHECKSUM'

            elif self._parse_state == 'WAIT_CHECKSUM':
                expected = self._checksum & 0xFF
                if b == expected:
                    self._parse_state = 'WAIT_END'
                    self._frame_data.append(b)
                else:
                    self.error_occurred.emit(
                        f"校验和不匹配: 收到=0x{b:02X} 计算=0x{expected:02X}"
                    )
                    self._parse_state = 'WAIT_START'
                self._rx_buffer = self._rx_buffer[1:]

            elif self._parse_state == 'WAIT_END':
                if b == FRAME_END:
                    self._frame_data.append(FRAME_END)
                    if len(self._data_buffer) >= 2:
                        cmd = self._data_buffer[0]
                        params = bytes(self._data_buffer[1:])
                    elif len(self._data_buffer) == 1:
                        cmd = self._data_buffer[0]
                        params = b''
                    else:
                        cmd = 0
                        params = b''
                    self.response_received.emit(cmd, params)
                self._parse_state = 'WAIT_START'
                self._rx_buffer = self._rx_buffer[1:]

# === Main Window ===

class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("WT2003H M09 上位机 v1.0")
        self.setWindowIcon(QIcon(os.path.join(os.path.dirname(__file__), 'resource', 'WT.ico')))
        self.setMinimumSize(820, 600)
        self.resize(860, 680)

        self._connected = False
        self._vol_debounce_timer = QTimer()
        self._vol_debounce_timer.setSingleShot(True)
        self._vol_debounce_timer.setInterval(150)
        self._vol_debounce_timer.timeout.connect(self._send_volume)
        self._pending_volume = 15

        self._log_counter = 0

        # Worker thread
        self._thread = QThread()
        self._worker = SerialWorker()
        self._worker.moveToThread(self._thread)

        self._worker.command_sent.connect(self._log_tx)
        self._worker.response_received.connect(self._handle_response)
        self._worker.error_occurred.connect(self._show_error)
        self._worker.connection_changed.connect(self._on_connection_changed)

        self._thread.start()

        self._build_ui()
        self._wire_signals()
        self._update_ui_state()

    # ---- UI Construction ----

    def _build_ui(self):
        central = QWidget()
        self.setCentralWidget(central)
        root = QVBoxLayout(central)
        root.setSpacing(8)
        root.setContentsMargins(10, 10, 10, 10)

        root.addWidget(self._build_serial_panel())
        root.addLayout(self._build_middle_panels())
        root.addWidget(self._build_query_panel())
        root.addWidget(self._build_log_panel(), 1)

        self._status_bar = QStatusBar()
        self.setStatusBar(self._status_bar)
        self._status_bar.showMessage("未连接")

    def _build_serial_panel(self):
        gb = QGroupBox("串口设置")
        h = QHBoxLayout(gb)

        h.addWidget(QLabel("串口:"))
        self._combo_com = QComboBox()
        self._combo_com.setMinimumWidth(90)
        h.addWidget(self._combo_com)

        self._btn_refresh = QPushButton("刷新")
        self._btn_refresh.setFixedWidth(70)
        h.addWidget(self._btn_refresh)

        h.addWidget(QLabel("波特率:"))
        self._combo_baud = QComboBox()
        self._combo_baud.setEditable(True)
        for r in BAUD_RATES:
            self._combo_baud.addItem(str(r))
        self._combo_baud.setCurrentText("115200")
        h.addWidget(self._combo_baud)

        self._btn_connect = QPushButton("连接")
        self._btn_connect.setFixedWidth(90)
        h.addWidget(self._btn_connect)

        self._lbl_status = QLabel("  未连接")
        font = self._lbl_status.font()
        font.setBold(True)
        self._lbl_status.setFont(font)
        h.addWidget(self._lbl_status)

        h.addStretch()
        return gb

    def _build_middle_panels(self):
        row = QHBoxLayout()

        # -- Playback Control --
        pbc = QGroupBox("播放控制")
        grid = QGridLayout(pbc)

        grid.addWidget(QLabel("索引 (1-65535):"), 0, 0)
        self._spin_index = QSpinBox()
        self._spin_index.setRange(1, 65535)
        self._spin_index.setValue(1)
        grid.addWidget(self._spin_index, 0, 1)
        self._btn_play_idx = QPushButton("索引播放")
        grid.addWidget(self._btn_play_idx, 0, 2)

        grid.addWidget(QLabel("文件名 (≤8字节):"), 1, 0)
        self._edit_filename = QLineEdit()
        self._edit_filename.setMaxLength(8)
        self._edit_filename.setText("0001")
        self._edit_filename.setPlaceholderText("ASCII/GBK编码, 最长8字节")
        grid.addWidget(self._edit_filename, 1, 1)
        self._btn_play_fn = QPushButton("文件名播放")
        grid.addWidget(self._btn_play_fn, 1, 2)

        btn_row = QHBoxLayout()
        self._btn_pause = QPushButton("暂停/续播")
        self._btn_stop  = QPushButton("停止")
        self._btn_next  = QPushButton("下一曲")
        self._btn_prev  = QPushButton("上一曲")
        btn_row.addWidget(self._btn_pause)
        btn_row.addWidget(self._btn_stop)
        grid.addLayout(btn_row, 2, 0, 1, 3)

        btn_row2 = QHBoxLayout()
        btn_row2.addWidget(self._btn_next)
        btn_row2.addWidget(self._btn_prev)
        grid.addLayout(btn_row2, 3, 0, 1, 3)

        row.addWidget(pbc)

        # -- Volume & Mode --
        vm = QGroupBox("音量与模式")
        vbox = QVBoxLayout(vm)

        vbox.addWidget(QLabel("音量 (0-31):"))
        vol_row = QHBoxLayout()
        self._slider_vol = QSlider(Qt.Horizontal)
        self._slider_vol.setRange(0, 31)
        self._slider_vol.setValue(15)
        vol_row.addWidget(self._slider_vol)
        self._lbl_vol_val = QLabel("15 / 31")
        self._lbl_vol_val.setMinimumWidth(55)
        vol_row.addWidget(self._lbl_vol_val)
        vbox.addLayout(vol_row)

        vbox.addWidget(QLabel("播放模式:"))
        self._radio_single_no  = QRadioButton("单曲不循环")
        self._radio_single_yes = QRadioButton("单曲循环")
        self._radio_all        = QRadioButton("全部循环")
        self._radio_random     = QRadioButton("随机播放")
        self._radio_single_no.setChecked(True)
        for rb in [self._radio_single_no, self._radio_single_yes,
                    self._radio_all, self._radio_random]:
            vbox.addWidget(rb)

        vbox.addStretch()
        row.addWidget(vm)
        return row

    def _build_query_panel(self):
        gb = QGroupBox("查询与系统")
        vbox = QVBoxLayout(gb)

        btn_row = QHBoxLayout()
        self._btn_q_ver   = QPushButton("查询版本")
        self._btn_q_vol   = QPushButton("查询音量")
        self._btn_q_stat  = QPushButton("查询状态")
        btn_row.addWidget(self._btn_q_ver)
        btn_row.addWidget(self._btn_q_vol)
        btn_row.addWidget(self._btn_q_stat)
        vbox.addLayout(btn_row)

        result_row = QHBoxLayout()
        result_row.addWidget(QLabel("结果:"))
        self._lbl_result = QLineEdit()
        self._lbl_result.setReadOnly(True)
        self._lbl_result.setPlaceholderText("返回结果将显示在此...")
        result_row.addWidget(self._lbl_result)
        vbox.addLayout(result_row)

        return gb

    def _build_log_panel(self):
        gb = QGroupBox("指令日志")
        vbox = QVBoxLayout(gb)

        hdr = QHBoxLayout()
        hdr.addWidget(QLabel("收发日志:"))
        hdr.addStretch()
        self._btn_clear_log = QPushButton("清空")
        self._btn_clear_log.setFixedWidth(60)
        hdr.addWidget(self._btn_clear_log)
        vbox.addLayout(hdr)

        self._log_widget = QTextEdit()
        self._log_widget.setReadOnly(True)
        self._log_widget.setFont(QFont("Consolas", 10))
        self._log_widget.document().setMaximumBlockCount(500)
        vbox.addWidget(self._log_widget)
        return gb

    # ---- Signal Wiring ----

    def _wire_signals(self):
        self._btn_refresh.clicked.connect(self._refresh_ports)
        self._btn_connect.clicked.connect(self._toggle_connection)
        self._btn_clear_log.clicked.connect(self._log_widget.clear)

        self._btn_play_idx.clicked.connect(self._cmd_play_index)
        self._btn_play_fn.clicked.connect(self._cmd_play_filename)
        self._btn_pause.clicked.connect(lambda: self._send_cmd(CMD_PAUSE))
        self._btn_stop.clicked.connect(lambda: self._send_cmd(CMD_STOP))
        self._btn_next.clicked.connect(lambda: self._send_cmd(CMD_NEXT))
        self._btn_prev.clicked.connect(lambda: self._send_cmd(CMD_PREV))

        self._slider_vol.valueChanged.connect(self._on_vol_slider)
        self._slider_vol.sliderMoved.connect(lambda v: self._lbl_vol_val.setText(f"{v} / 31"))
        self._slider_vol.valueChanged.connect(lambda v: self._lbl_vol_val.setText(f"{v} / 31"))

        for i, rb in enumerate([self._radio_single_no, self._radio_single_yes,
                                 self._radio_all, self._radio_random]):
            rb.clicked.connect(lambda checked, m=i: self._cmd_set_mode(m))

        self._btn_q_ver.clicked.connect(lambda: self._send_cmd(CMD_QUERY_VER))
        self._btn_q_vol.clicked.connect(lambda: self._send_cmd(CMD_QUERY_VOL))
        self._btn_q_stat.clicked.connect(lambda: self._send_cmd(CMD_QUERY_STATUS))

    # ---- Command Senders ----

    def _send_cmd(self, cmd, params=b''):
        if not self._connected:
            return
        frame = build_frame(cmd, params)
        QTimer.singleShot(0, lambda: self._worker.send_command(frame))

    def _cmd_play_index(self):
        idx = self._spin_index.value()
        params = bytes([(idx >> 8) & 0xFF, idx & 0xFF])
        self._send_cmd(CMD_PLAY_INDEX, params)

    def _cmd_play_filename(self):
        name = self._edit_filename.text().strip()
        if not name:
            return
        try:
            params = name.encode('gbk')
        except UnicodeEncodeError:
            params = name.encode('ascii', errors='replace')
        if len(params) > 8:
            QMessageBox.warning(self, "提示",
                "文件名编码后不能超过8字节（中文每个字占2字节）。")
            return
        self._send_cmd(CMD_PLAY_FILE, params)

    def _on_vol_slider(self, val):
        self._pending_volume = val
        self._vol_debounce_timer.start()

    def _send_volume(self):
        self._send_cmd(CMD_VOLUME, bytes([self._pending_volume]))

    def _cmd_set_mode(self, mode):
        self._send_cmd(CMD_PLAY_MODE, bytes([mode]))

    # ---- Response Handler ----

    @pyqtSlot(int, bytes)
    def _handle_response(self, cmd, params):
        if cmd in (CMD_PAUSE, CMD_STOP, CMD_NEXT, CMD_PREV,
                    CMD_PLAY_INDEX, CMD_PLAY_FILE, CMD_VOLUME,
                    CMD_PLAY_MODE):
            ack = params[0] if params else 0xFF
            if ack == 0x00:
                self._lbl_result.setText("成功")
            else:
                self._lbl_result.setText(f"应答: 0x{ack:02X}")

        elif cmd == CMD_QUERY_VER:
            try:
                ver = params.decode('ascii', errors='replace')
            except Exception:
                ver = format_hex(params)
            self._lbl_result.setText(f"版本: {ver}")

        elif cmd == CMD_QUERY_VOL:
            vol = params[0] if params else 0
            self._lbl_result.setText(f"当前音量: {vol} / 31")
            self._slider_vol.blockSignals(True)
            self._slider_vol.setValue(vol)
            self._lbl_vol_val.setText(f"{vol} / 31")
            self._slider_vol.blockSignals(False)

        elif cmd == CMD_QUERY_STATUS:
            status = params[0] if params else 0
            label = STATUS_LABELS.get(status, f"未知(0x{status:02X})")
            self._lbl_result.setText(f"状态: {label}")

        self._log_rx(cmd, params)

    # ---- Logging ----

    @pyqtSlot(bytes)
    def _log_tx(self, frame):
        self._log_counter += 1
        cmd = frame[2] if len(frame) > 2 else 0
        desc = self._cmd_desc(cmd)
        self._log_widget.append(
            f"<span style='color:#007acc'>#{self._log_counter:03d} TX: {format_hex(frame)}  ({desc})</span>"
        )
        self._scroll_log()

    def _log_rx(self, cmd, params):
        desc = self._cmd_desc(cmd)
        hex_str = format_hex(bytes([cmd]) + params) if params else format_hex(bytes([cmd]))
        self._log_widget.append(
            f"<span style='color:#16825d'>     RX: {hex_str}  ({desc})</span>"
        )
        self._scroll_log()

    def _scroll_log(self):
        self._log_widget.moveCursor(QTextCursor.End)

    def _cmd_desc(self, cmd):
        descriptions = {
            CMD_PLAY_INDEX: "索引播放", CMD_PLAY_FILE: "文件名播放",
            CMD_PAUSE: "暂停/续播", CMD_STOP: "停止",
            CMD_NEXT: "下一曲", CMD_PREV: "上一曲",
            CMD_VOLUME: "设置音量", CMD_PLAY_MODE: "设置模式",
            CMD_QUERY_VER: "查询版本", CMD_QUERY_VOL: "查询音量",
            CMD_QUERY_STATUS: "查询状态",
        }
        return descriptions.get(cmd, f"0x{cmd:02X}")

    # ---- Connection Management ----

    def _refresh_ports(self):
        self._combo_com.clear()
        for p in serial.tools.list_ports.comports():
            self._combo_com.addItem(p.device)

    def _toggle_connection(self):
        if self._connected:
            self._worker.disconnect_serial()
        else:
            port = self._combo_com.currentText().strip()
            if not port:
                QMessageBox.warning(self, "提示", "请选择串口。")
                return
            try:
                baud = int(self._combo_baud.currentText().strip())
            except ValueError:
                QMessageBox.warning(self, "提示", "无效的波特率。")
                return
            self._worker.connect_serial(port, baud)

    def _on_connection_changed(self, connected):
        self._connected = connected
        if connected:
            self._lbl_status.setText("  已连接")
            self._lbl_status.setStyleSheet("color: green;")
            self._btn_connect.setText("断开")
            self._status_bar.showMessage("已连接")
        else:
            self._lbl_status.setText("  未连接")
            self._lbl_status.setStyleSheet("color: red;")
            self._btn_connect.setText("连接")
            self._status_bar.showMessage("未连接")
        self._update_ui_state()

    def _update_ui_state(self):
        enabled = self._connected
        for w in [self._btn_play_idx, self._btn_play_fn, self._btn_pause,
                  self._btn_stop, self._btn_next, self._btn_prev,
                  self._slider_vol, self._edit_filename, self._spin_index,
                  self._radio_single_no, self._radio_single_yes,
                  self._radio_all, self._radio_random,
                  self._btn_q_ver, self._btn_q_vol, self._btn_q_stat]:
            w.setEnabled(enabled)

    # ---- Error Display ----

    @pyqtSlot(str)
    def _show_error(self, msg):
        self._status_bar.showMessage(f"错误: {msg}")
        self._log_widget.append(
            f"<span style='color:#cd3131'>[ERROR] {msg}</span>"
        )
        self._scroll_log()

    # ---- Lifecycle ----

    def closeEvent(self, event):
        self._worker.disconnect_serial()
        self._thread.quit()
        self._thread.wait(2000)
        event.accept()

# === Entry Point ===

def main():
    # High DPI support — must be set before QApplication is created
    if hasattr(Qt, 'AA_EnableHighDpiScaling'):
        QApplication.setAttribute(Qt.AA_EnableHighDpiScaling, True)
    if hasattr(Qt, 'AA_UseHighDpiPixmaps'):
        QApplication.setAttribute(Qt.AA_UseHighDpiPixmaps, True)

    app = QApplication(sys.argv)
    app.setStyle('Fusion')

    # Professional light theme
    app.setStyleSheet("""
        QMainWindow { background-color: #f0f0f0; }
        QGroupBox { font-weight: bold; border: 1px solid #c0c0c0;
                    border-radius: 5px; margin-top: 10px; padding-top: 16px; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; }
        QPushButton { padding: 5px 14px; border: 1px solid #a0a0a0;
                      border-radius: 4px; background-color: #e8e8e8; }
        QPushButton:hover { background-color: #d0d0d0; }
        QPushButton:pressed { background-color: #c0c0c0; }
        QPushButton:disabled { color: #a0a0a0; }
        QComboBox, QSpinBox, QLineEdit { padding: 3px 6px; border: 1px solid #a0a0a0;
                                          border-radius: 3px; background: white; }
        QSlider::groove:horizontal { border: 1px solid #a0a0a0; height: 6px;
                                      background: #e0e0e0; border-radius: 3px; }
        QSlider::handle:horizontal { background: #0078d4; border: 1px solid #005a9e;
                                      width: 16px; margin: -5px 0; border-radius: 8px; }
        QTextEdit { border: 1px solid #a0a0a0; border-radius: 3px; background: white; }
        QStatusBar { border-top: 1px solid #c0c0c0; }
    """)

    window = MainWindow()
    window._refresh_ports()
    window.show()

    sys.exit(app.exec_())

if __name__ == '__main__':
    main()
