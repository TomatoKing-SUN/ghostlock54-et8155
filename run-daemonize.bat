@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0run-daemonize.ps1" %*
echo.
pause
