# -*- mode: python ; coding: utf-8 -*-
"""PyInstaller spec for WT2003H M09 PC Tool"""

import os

# Use onedir mode — faster startup than onefile, and PyQt5 works more reliably
# Output will be: dist/WT2003H_M09_Tool/

block_cipher = None

a = Analysis(
    ['wt2003h_tool.py'],
    pathex=[],
    binaries=[],
    datas=[(os.path.join('resource', 'WT.ico'), 'resource')],
    hiddenimports=[
        'serial',
        'serial.tools.list_ports',
        'serial.tools.list_ports_common',
        'serial.tools.list_ports_windows',
        'PyQt5.sip',
        'PyQt5.QtCore',
        'PyQt5.QtGui',
        'PyQt5.QtWidgets',
    ],
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=[
        'tkinter',
        'matplotlib',
        'numpy',
        'pandas',
        'PIL',
        'cv2',
    ],
    win_no_prefer_redirects=False,
    win_private_assemblies=False,
    cipher=block_cipher,
    noarchive=False,
)

pyz = PYZ(a.pure, a.zipped_data, cipher=block_cipher)

exe = EXE(
    pyz,
    a.scripts,
    a.binaries,
    a.zipfiles,
    a.datas,
    [],
    name='WT2003H_M09_Tool',
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=True,
    upx_exclude=[],
    runtime_tmpdir=None,
    console=False,
    disable_windowed_traceback=False,
    argv_emulation=False,
    target_arch=None,
    codesign_identity=None,
    entitlements_file=None,
    icon=os.path.join('resource', 'WT.ico'),
)
