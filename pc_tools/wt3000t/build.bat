@echo off
chcp 65001 >nul
echo ========================================
echo  WT3000T TTS PC Tool - Build Script
echo ========================================
echo.

python -c "import PyInstaller" >nul 2>&1
if errorlevel 1 (
    echo [ERROR] PyInstaller not found. Installing...
    pip install pyinstaller
    if errorlevel 1 (
        echo [ERROR] Failed to install PyInstaller.
        pause
        exit /b 1
    )
)

echo [1/3] Cleaning old build artifacts...
if exist build rmdir /s /q build
if exist dist rmdir /s /q dist
echo         Done.

echo [2/3] Building executable with PyInstaller...
python -m PyInstaller --clean wt3000t_tool.spec
if errorlevel 1 (
    echo.
    echo [ERROR] Build failed!
    pause
    exit /b 1
)

echo [3/3] Build completed!
echo.
echo Output directory: dist\WT3000T_TTS_Tool\
echo Executable:       dist\WT3000T_TTS_Tool\WT3000T_TTS_Tool.exe
echo.

echo ========================================
echo  Build successful!
echo ========================================
pause
