@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0check-device.ps1" %*
echo.
pause
