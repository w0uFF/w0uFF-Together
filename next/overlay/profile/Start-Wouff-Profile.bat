@echo off
setlocal
powershell.exe -NoProfile -File "%~dp0Start-Wouff-Profile.ps1" -RegisterForRestart %*
if errorlevel 1 (
  echo Profile selection stopped safely.
  pause
  exit /b 1
)
exit /b 0
