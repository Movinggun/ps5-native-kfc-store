@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Native Store
cd /d "%~dp0"

set "NODE_COMMAND="
where node.exe >nul 2>nul
if not errorlevel 1 (
  node -e "const v=process.versions.node.split('.').map(Number);process.exit(v[0]>22||v[0]===22&&v[1]>=13?0:1)" >nul 2>nul
  if not errorlevel 1 (
    where npm.cmd >nul 2>nul
    if not errorlevel 1 set "NODE_COMMAND=node.exe"
  )
)

if not defined NODE_COMMAND (
  echo Preparing a local Node.js runtime. This needs internet access once.
  "%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\ensure-portable-node.ps1" -BackendRoot "%CD%"
  if errorlevel 1 (
    echo.
    echo Native Store could not prepare Node.js. Read the message above and try again.
    pause
    exit /b 1
  )
  set "NODE_COMMAND=%~dp0.runtime\node\node.exe"
  set "PATH=%~dp0.runtime\node;%PATH%"
)

"%NODE_COMMAND%" start.js --open
if errorlevel 1 (
  echo.
  echo Native Store could not start. Read the message above, then try again.
  pause
  exit /b 1
)
