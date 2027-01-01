@echo off
setlocal
set PYTHONUTF8=1
cd /d "%~dp0"
if defined DEVKITPRO set "PATH=%DEVKITPRO%\devkitARM\bin;%DEVKITPRO%\tools\bin;%PATH%"
set "PYTHON=python"
if exist ".venv\Scripts\python.exe" set "PYTHON=.venv\Scripts\python.exe"
"%PYTHON%" -B -u tools\builder.py %*
set "RESULT=%ERRORLEVEL%"
if "%~1"=="" pause
exit /b %RESULT%
