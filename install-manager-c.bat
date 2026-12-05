@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install-manager-c.ps1" %*
echo.
pause
