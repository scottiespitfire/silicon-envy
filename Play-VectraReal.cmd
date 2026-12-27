@echo off
setlocal
title Silicon Envy - GPU Tycoon 0.21.46
python "%~dp0Tools\Vectra.py" play
set "result=%errorlevel%"
if not "%result%"=="0" pause
exit /b %result%
