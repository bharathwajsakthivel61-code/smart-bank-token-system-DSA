@echo off
setlocal EnableExtensions
cd /d "%~dp0"

call build.bat
if errorlevel 1 (
    pause
    exit /b 1
)

echo.
echo Starting Smart Bank Token System...
echo.
SmartBankTokenSystem.exe

echo.
pause
