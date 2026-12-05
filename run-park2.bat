@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0run-park2.ps1" %*
echo.
pause
