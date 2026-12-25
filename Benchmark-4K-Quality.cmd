@echo off
setlocal
title Silicon Envy - Native 4K Quality benchmark
pushd "%~dp0" || exit /b 1
set "result=1"
if not "%POWERSHELL_TELEMETRY_OPTOUT%"=="1" (
    echo This session did not inherit POWERSHELL_TELEMETRY_OPTOUT=1.
    echo Reopen the app that started this test after saving the opt-out.
    goto finish
)
if not exist "Tools\Vectra.py" (
    echo Cannot find Tools\Vectra.py in the project.
    goto finish
)
if not exist "Saved\Logs" mkdir "Saved\Logs"
if not exist "Saved\Logs" goto finish
set "report=Saved\Logs\Quality4K-%RANDOM%-%RANDOM%.txt"
if exist "%report%" goto finish
echo PowerShell telemetry opt-out verified in the benchmark environment.
echo Native 3840 x 2160   Quality   100%% scale   Outdoor route
echo The game runs offscreen. Leave this window open until the results appear.
echo.
python -u "Tools\Vectra.py" outdoorprofile --workspace --uhd --preset quality --scale 100 --no-build > "%report%" 2>&1
set "result=%errorlevel%"
type "%report%"
echo.
echo Local report saved in %report%
if not "%result%"=="0" echo Test incomplete. Exclude partial timings.
:finish
popd
pause
exit /b %result%
