@echo off
setlocal
title Silicon Envy - GPU Tycoon 0.21.54
if not exist "%~dp0..\RenderingLab\RTX-Play51\Binaries\Win64\UnrealEditor-Vectra.dll" goto regular
python -I -B -c "import ctypes,sys;sys.exit(51 if ctypes.windll.user32.GetAsyncKeyState(0x10) & 0x8000 else 0)"
if not "%errorlevel%"=="51" goto regular
"%~dp0Play-RTX.cmd"
:regular
python "%~dp0Tools\Vectra.py" play
set "result=%errorlevel%"
if not "%result%"=="0" pause
exit /b %result%
