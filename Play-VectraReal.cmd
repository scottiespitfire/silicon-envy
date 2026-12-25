@echo off
setlocal
title Silicon Envy - AGY 0.21.30
python "%~dp0Tools\Vectra.py" play
set "result=%errorlevel%"
if not "%result%"=="0" pause
exit /b %result%
