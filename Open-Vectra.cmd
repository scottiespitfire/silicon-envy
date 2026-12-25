@echo off
setlocal
python "%~dp0Tools\Vectra.py" editor
set "result=%errorlevel%"
if not "%result%"=="0" pause
exit /b %result%
