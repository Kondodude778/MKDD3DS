@echo off
if "%~1"=="" (
  echo Drag a raw PAL GameCube ISO onto this file.
  pause
  exit /b 2
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Build-PAL.ps1" -Disc "%~1" %2 %3
set "BUILD_RESULT=%ERRORLEVEL%"
pause
exit /b %BUILD_RESULT%
