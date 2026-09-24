@echo off
chcp 65001 >nul
echo ========================================
echo  WT2003H M09 PC Tool - Build Script
echo ========================================
echo.

:: Check if PyInstaller is installed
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
python -m PyInstaller --clean wt2003h_tool.spec
if errorlevel 1 (
    echo.
    echo [ERROR] Build failed!
    pause
    exit /b 1
)

echo [3/3] Build completed!
echo.
echo Output directory: dist\WT2003H_M09_Tool\
echo Executable:       dist\WT2003H_M09_Tool\WT2003H_M09_Tool.exe
echo.

:: Copy resource folder to dist (PyInstaller handles this via .spec, but double-check)
echo Verifying resources...
if exist "dist\WT2003H_M09_Tool\resource\WT.ico" (
    echo         Resource folder OK.
) else (
    echo         Copying resource folder...
    xcopy /e /i /y resource "dist\WT2003H_M09_Tool\resource" >nul
)

echo.
echo ========================================
echo  Build successful!
echo ========================================
pause
