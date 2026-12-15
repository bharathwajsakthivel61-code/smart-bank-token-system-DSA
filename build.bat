@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "GCC="

rem 1) Prefer a compiler that is already on PATH.
where gcc >nul 2>nul
if not errorlevel 1 set "GCC=gcc"

rem 2) WinLibs installed with winget (this machine has it).
if not defined GCC (
    for /d %%D in ("%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_*") do (
        if exist "%%~fD\mingw64\bin\gcc.exe" set "GCC=%%~fD\mingw64\bin\gcc.exe"
    )
)

rem 3) Common MinGW / MSYS2 locations.
if not defined GCC if exist "C:\msys64\mingw64\bin\gcc.exe" set "GCC=C:\msys64\mingw64\bin\gcc.exe"
if not defined GCC if exist "C:\MinGW\bin\gcc.exe" set "GCC=C:\MinGW\bin\gcc.exe"
if not defined GCC if exist "C:\mingw64\bin\gcc.exe" set "GCC=C:\mingw64\bin\gcc.exe"
if not defined GCC if exist "C:\TDM-GCC-64\bin\gcc.exe" set "GCC=C:\TDM-GCC-64\bin\gcc.exe"

if not defined GCC (
    echo.
    echo [ERROR] A C compiler was not found.
    echo.
    echo Install MinGW GCC with one of these commands:
    echo     winget install BrechtSanders.WinLibs.POSIX.UCRT
    echo.
    echo Or install MSYS2 and add its mingw64\bin folder to PATH.
    echo You can also open SmartBankTokenSystem.sln in Visual Studio.
    echo.
    exit /b 1
)

echo Using compiler: %GCC%
echo.

"%GCC%" -std=c11 -g -Wall -Wextra -static -I include src\main.c src\datastructures.c src\ui.c -o SmartBankTokenSystem.exe

if errorlevel 1 (
    echo.
    echo [ERROR] Build failed. Read the messages above.
    exit /b 1
)

echo.
echo [OK] Build successful: SmartBankTokenSystem.exe
exit /b 0
