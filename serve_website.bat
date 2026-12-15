@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "PORT=8080"
if not "%~1"=="" set "PORT=%~1"

echo Starting the SmartBank website server on port %PORT%...
start "SmartBank website server" cmd /k powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0serve_website.ps1" -Port %PORT%

timeout /t 3 >nul

start "" "http://localhost:%PORT%/index.html"
start "" "http://localhost:%PORT%/tv.html"

echo.
echo Desk dashboard : http://localhost:%PORT%/index.html
echo TV display     : http://localhost:%PORT%/tv.html
echo.
echo Keep the "SmartBank website server" window open while using the demo.
echo Close that window to stop the server.
