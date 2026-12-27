@echo off
setlocal
set "POWERSHELL_TELEMETRY_OPTOUT=1"
set "OTEL_SDK_DISABLED=true"
set "VSCMD_SKIP_SENDTELEMETRY=1"
set "DOTNET_CLI_TELEMETRY_OPTOUT=1"
rem Limit PATH in this process so VS can initialize even with quoted tool paths.
set "PATH=%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\Wbem;%SystemRoot%\System32\WindowsPowerShell\v1.0"
pushd "%~dp0.."
set "vectraLocator=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%vectraLocator%" goto :noCompiler
set "vectraVS="
pushd "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
for /f "delims=" %%i in ('vswhere.exe -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "vectraVS=%%i"
popd
if not defined vectraVS goto :noCompiler
if not exist "Intermediate\Tests" mkdir "Intermediate\Tests"
set "TEMP=%CD%\Intermediate\Tests"
set "TMP=%TEMP%"
call "%vectraVS%\Common7\Tools\VsDevCmd.bat" -no_logo -arch=x64 -host_arch=x64
if not "%errorlevel%"=="0" exit /b 1
for %%T in (RelayDiagnostics39Test Buyer39Test BenchFeel39Test PowerOnTest Seal37Test Opening36Test FirstWorkshopTest FounderProfileTest MovingCartonsTest WorkshopInteractionTest WorkshopEquipmentTest HomePlacementTest LayoutPresetsScenarios LayoutPresetsSerialization DesignSessionTest FoundryScenarios GpuEditionTest PairOrdersTest RelayPremiumTest BenchHeatTest RadioContinuityTest) do (
    cl.exe /nologo /utf-8 /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\Workflow%%T.obj" /Fe"Intermediate\Tests\Workflow%%T.exe" "Tests\%%T.cpp" /link kernel32.lib || exit /b 1
    "Intermediate\Tests\Workflow%%T.exe" || exit /b 1
    echo VERIFIED %%T
)
exit /b 0
:noCompiler
exit /b 2
