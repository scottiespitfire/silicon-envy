@echo off
setlocal
python "%~dp0Tools\Vectra.py" play
set "result=%errorlevel%"
if not "%result%"=="0" pause
exit /b %result%
