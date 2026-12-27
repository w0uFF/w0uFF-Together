@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Publish-Wiki.ps1"
set "result=%ERRORLEVEL%"
echo.
pause
exit /b %result%
