@echo off
setlocal
title Silicon Envy - RTX Beta
python -I -B "%~dp0Tools\RTXPlay.py" play
set "result=%errorlevel%"
if not "%result%"=="0" pause
exit /b %result%
