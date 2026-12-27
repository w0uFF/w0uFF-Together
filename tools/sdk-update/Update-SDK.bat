@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Update-SDK.ps1" %*
if errorlevel 1 echo SDK update blocked. Read the error above.
pause
