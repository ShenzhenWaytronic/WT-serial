#!/usr/bin/env python3
"""
WT3000T TTS PC Tool
PC host software for WT3000T TTS (Text-to-Speech) module via serial port.
Protocol: 7E | LenH | LenL | Data(N bytes) | Checksum | EF
"""

import sys
import os
import queue
from PyQt5.QtWidgets import (
    QApplication, QMainWindow, QWidget, QGroupBox, QLabel,
    QComboBox, QPushButton, QSlider, QRadioButton, QTextEdit,
    QLineEdit, QHBoxLayout, QVBoxLayout, QGridLayout,
    QStatusBar, QMessageBox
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

MODULE_HEADER = bytes([0x01, 0x00, 0x03])

VOICE_TAGS = [
    ("[m3]",  "艾佳 (女声)"),
    ("[m51]", "艾诚 (男声)"),
    ("[m52]", "艾达 (男声)"),
    ("[m53]", "艾琪 (女声)"),
    ("[m54]", "唐老鸭 (效果器)"),
    ("[m55]", "艾彤 (女童声)"),
]

BAUD_RATES = [4800, 9600, 14400, 19200, 38400, 57600,
              115200, 230400, 460800, 921600]

TTS_PACKET_MAX = 255  # max text bytes per TTS sub-packet

# === Protocol Helpers ===

def build_frame(data):
    """Build frame with 2-byte length: 7E | LenH | LenL | Data | Checksum | EF"""
    frame_len = len(data) + 3   # +3: checksum + end byte + len high byte overhead
    checksum = ((frame_len >> 8) + (frame_len & 0xFF) + sum(data)) & 0xFF
    return (bytes([FRAME_START, (frame_len >> 8) & 0xFF, frame_len & 0xFF])
            + data + bytes([checksum, FRAME_END]))

def format_hex(data):
    return ' '.join(f'{b:02X}' for b in data)

def build_tts_data(text_bytes):
    """Build data payload for TTS text: module header + TTS packets"""
    data = bytearray(MODULE_HEADER)
    remaining = text_bytes
    while remaining:
        chunk = remaining[:TTS_PACKET_MAX]
        remaining = remaining[TTS_PACKET_MAX:]
        data.extend([0x03, 0xE8, len(chunk)])
        data.extend(chunk)
    return bytes(data)

def build_set_coder_data(coder):
    """Build data payload: module header + set coder command"""
    return MODULE_HEADER + bytes([0x03, 0xEF, 0x01, coder])

def build_set_volume_data(vol):
    """Build data payload: module header + set volume command"""
    return MODULE_HEADER + bytes([0x00, 0xCC, 0x01, vol])

# === Serial Worker ===

class SerialWorker(QObject):
    command_sent      = pyqtSignal(bytes)
    response_received = pyqtSignal(bytes)
    error_occurred    = pyqtSignal(str)
    connection_changed = pyqtSignal(bool)

    def __init__(self):
        super().__init__()
        self._serial = None
        self._send_queue = queue.Queue()
        self._rx_buffer = bytearray()
        self._parse_state = 'WAIT_START'
        self._frame_len = 0        # full frame_len value (2-byte decoded)
        self._data_bytes_needed = 0
        self._data_buffer = bytearray()
        self._frame_data = bytearray()
        self._checksum = 0
        self._len_high = 0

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
                    self._parse_state = 'WAIT_LEN_H'
                    self._frame_data = bytearray([FRAME_START])
                    self._checksum = 0
                self._rx_buffer = self._rx_buffer[1:]

            elif self._parse_state == 'WAIT_LEN_H':
                self._len_high = b
                self._frame_data.append(b)
                self._parse_state = 'WAIT_LEN_L'
                self._rx_buffer = self._rx_buffer[1:]

            elif self._parse_state == 'WAIT_LEN_L':
                self._frame_len = (self._len_high << 8) | b
                if self._frame_len < 3:
                    self._parse_state = 'WAIT_START'
                    self._rx_buffer = self._rx_buffer[1:]
                    continue
                self._frame_data.append(b)
                self._checksum = self._len_high + b   # sum of both length bytes
                self._data_bytes_needed = self._frame_len - 3
                self._parse_state = 'WAIT_DATA'
                self._data_buffer = bytearray()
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
                    self.response_received.emit(bytes(self._data_buffer))
                self._parse_state = 'WAIT_START'
                self._rx_buffer = self._rx_buffer[1:]

# === Main Window ===

class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("WT3000T TTS 上位机 v1.0")
        self.setWindowIcon(QIcon(os.path.join(os.path.dirname(__file__),
                                               '..', 'm09_wt2003h', 'resource', 'WT.ico')))
        self.setMinimumSize(840, 700)
        self.resize(860, 750)

        self._connected = False
        self._vol_debounce_timer = QTimer()
        self._vol_debounce_timer.setSingleShot(True)
        self._vol_debounce_timer.setInterval(150)
        self._vol_debounce_timer.timeout.connect(self._send_volume)
        self._pending_volume = 15

        self._log_counter = 0
        self._current_coder = 0x06  # default UTF-8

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
        root.addWidget(self._build_tts_input_panel(), 2)
        root.addLayout(self._build_control_panels())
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

    def _build_tts_input_panel(self):
        gb = QGroupBox("TTS 文本输入")
        vbox = QVBoxLayout(gb)

        self._edit_tts = QTextEdit()
        self._edit_tts.setPlaceholderText("在此输入要合成的文本...\n支持嵌入标签如 [m3]你好、[s5]快一点")
        self._edit_tts.setFont(QFont("Microsoft YaHei", 11))
        vbox.addWidget(self._edit_tts)

        btn_row = QHBoxLayout()
        self._btn_send_tts = QPushButton("发送 TTS")
        self._btn_send_tts.setFixedHeight(36)
        self._btn_send_tts.setStyleSheet("font-weight: bold; background-color: #0078d4; color: white;")
        self._btn_clear_text = QPushButton("清空文本")
        btn_row.addWidget(self._btn_send_tts)
        btn_row.addWidget(self._btn_clear_text)
        btn_row.addStretch()
        vbox.addLayout(btn_row)

        return gb

    def _build_control_panels(self):
        row = QHBoxLayout()

        # -- Voice & Control Tags --
        tag_gb = QGroupBox("控制标签")
        tag_vbox = QVBoxLayout(tag_gb)

        tag_vbox.addWidget(QLabel("发音人:"))
        voice_grid = QGridLayout()
        for i, (tag, name) in enumerate(VOICE_TAGS):
            btn = QPushButton(f"{tag} {name}")
            btn.setFixedHeight(28)
            btn.clicked.connect(lambda checked, t=tag: self._insert_tag(t))
            voice_grid.addWidget(btn, i // 2, i % 2)
        tag_vbox.addLayout(voice_grid)

        tag_vbox.addWidget(QLabel("语速: [s0]~[s10]"))
        speed_row = QHBoxLayout()
        self._slider_speed = QSlider(Qt.Horizontal)
        self._slider_speed.setRange(0, 10)
        self._slider_speed.setValue(5)
        speed_row.addWidget(self._slider_speed)
        self._lbl_speed = QLabel("[s5]")
        self._lbl_speed.setMinimumWidth(40)
        speed_row.addWidget(self._lbl_speed)
        tag_vbox.addLayout(speed_row)

        tag_vbox.addWidget(QLabel("音调: [t0]~[t10]"))
        tone_row = QHBoxLayout()
        self._slider_tone = QSlider(Qt.Horizontal)
        self._slider_tone.setRange(0, 10)
        self._slider_tone.setValue(5)
        tone_row.addWidget(self._slider_tone)
        self._lbl_tone = QLabel("[t5]")
        self._lbl_tone.setMinimumWidth(40)
        tone_row.addWidget(self._lbl_tone)
        tag_vbox.addLayout(tone_row)

        tag_vbox.addStretch()
        row.addWidget(tag_gb)

        # -- Volume & Encoding --
        set_gb = QGroupBox("音量与编码")
        vbox = QVBoxLayout(set_gb)

        vbox.addWidget(QLabel("音量 (0-30):"))
        vol_row = QHBoxLayout()
        self._slider_vol = QSlider(Qt.Horizontal)
        self._slider_vol.setRange(0, 30)
        self._slider_vol.setValue(15)
        vol_row.addWidget(self._slider_vol)
        self._lbl_vol_val = QLabel("15 / 30")
        self._lbl_vol_val.setMinimumWidth(55)
        vol_row.addWidget(self._lbl_vol_val)
        vbox.addLayout(vol_row)

        vbox.addWidget(QLabel("编码格式:"))
        self._radio_utf8 = QRadioButton("UTF-8")
        self._radio_gbk  = QRadioButton("GBK")
        self._radio_ascii = QRadioButton("ASCII")
        self._radio_utf8.setChecked(True)
        vbox.addWidget(self._radio_utf8)
        vbox.addWidget(self._radio_gbk)
        vbox.addWidget(self._radio_ascii)

        vbox.addStretch()
        row.addWidget(set_gb)

        return row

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
        self._btn_clear_text.clicked.connect(self._edit_tts.clear)

        self._btn_send_tts.clicked.connect(self._send_tts)

        self._slider_vol.valueChanged.connect(self._on_vol_slider)
        self._slider_vol.sliderMoved.connect(lambda v: self._lbl_vol_val.setText(f"{v} / 30"))
        self._slider_vol.valueChanged.connect(lambda v: self._lbl_vol_val.setText(f"{v} / 30"))

        self._slider_speed.valueChanged.connect(lambda v: self._lbl_speed.setText(f"[s{v}]"))
        self._slider_tone.valueChanged.connect(lambda v: self._lbl_tone.setText(f"[t{v}]"))

        self._radio_utf8.clicked.connect(lambda: self._set_coder(0x06))
        self._radio_gbk.clicked.connect(lambda: self._set_coder(0x02))
        self._radio_ascii.clicked.connect(lambda: self._set_coder(0x01))

    # ---- Actions ----

    def _send_raw(self, data):
        """Send raw data payload (without module header — it's included in data)."""
        if not self._connected:
            return
        frame = build_frame(data)
        QTimer.singleShot(0, lambda: self._worker.send_command(frame))

    def _send_tts(self):
        text = self._edit_tts.toPlainText().strip()
        if not text:
            return
        try:
            text_bytes = text.encode('utf-8' if self._current_coder == 0x06
                                     else 'gbk' if self._current_coder == 0x02
                                     else 'ascii')
        except UnicodeEncodeError as e:
            QMessageBox.warning(self, "提示", f"编码失败: {e}")
            return
        data = build_tts_data(text_bytes)
        self._send_raw(data)

    def _set_coder(self, coder):
        self._current_coder = coder
        self._send_raw(build_set_coder_data(coder))

    def _on_vol_slider(self, val):
        self._pending_volume = val
        self._vol_debounce_timer.start()

    def _send_volume(self):
        self._send_raw(build_set_volume_data(self._pending_volume))

    def _insert_tag(self, tag):
        """Insert a control tag at cursor position in the text edit."""
        cursor = self._edit_tts.textCursor()
        cursor.insertText(tag)
        self._edit_tts.setFocus()

    # ---- Response Handler ----

    @pyqtSlot(bytes)
    def _handle_response(self, data):
        info = format_hex(data) if len(data) <= 64 else format_hex(data[:64]) + " ..."
        self._log_widget.append(
            f"<span style='color:#16825d'>     RX: {info}</span>"
        )
        self._scroll_log()

    # ---- Logging ----

    @pyqtSlot(bytes)
    def _log_tx(self, frame):
        self._log_counter += 1
        desc = self._desc_frame(frame)
        info = format_hex(frame) if len(frame) <= 80 else format_hex(frame[:80]) + " ..."
        self._log_widget.append(
            f"<span style='color:#007acc'>#{self._log_counter:03d} TX: {info}  ({desc})</span>"
        )
        self._scroll_log()

    def _desc_frame(self, frame):
        """Describe the frame content."""
        if len(frame) < 6:
            return "?"
        data = frame[3:-2]  # skip 7E + LenH + LenL    skip Checksum + EF at end
        if len(data) < 3:
            return "?"
        # Check for module header
        if data[:3] == MODULE_HEADER:
            cmd = data[3:5]
            if cmd == b'\x03\xe8':
                text_len = data[5] if len(data) > 5 else 0
                return f"TTS 文本 ({text_len}字节)"
            elif cmd == b'\x03\xef':
                coder = data[5] if len(data) > 5 else 0
                names = {0x01: "ASCII", 0x02: "GBK", 0x06: "UTF-8"}
                return f"设置编码 ({names.get(coder, '?')})"
            elif cmd == b'\x00\xcc':
                vol = data[5] if len(data) > 5 else 0
                return f"设置音量 ({vol})"
            return f"数据 {len(data)}字节"
        return f"数据 {len(data)}字节"

    def _scroll_log(self):
        self._log_widget.moveCursor(QTextCursor.End)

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
        for w in [self._btn_send_tts, self._edit_tts, self._btn_clear_text,
                  self._slider_vol, self._slider_speed, self._slider_tone,
                  self._radio_utf8, self._radio_gbk, self._radio_ascii]:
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
    if hasattr(Qt, 'AA_EnableHighDpiScaling'):
        QApplication.setAttribute(Qt.AA_EnableHighDpiScaling, True)
    if hasattr(Qt, 'AA_UseHighDpiPixmaps'):
        QApplication.setAttribute(Qt.AA_UseHighDpiPixmaps, True)

    app = QApplication(sys.argv)
    app.setStyle('Fusion')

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
