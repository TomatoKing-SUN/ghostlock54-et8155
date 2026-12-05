@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0run-proven.ps1" %*
echo.
pause
