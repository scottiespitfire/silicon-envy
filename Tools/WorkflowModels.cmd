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
for %%T in (RelayDiagnostics39Test RelayClarity40Test Buyer39Test BenchFault47Test Jules47Test LocalNews47Test LateShift47Test BuyerContinuity40 BenchFeel39Test BenchFeel40Test Service41Test BenchService41Test Research42Test Expansion43Test GaragePlan44Test GarageLife48Test GarageRoute49Test StreetSchedule48Test LivingWorld48Test VisualResearchTest Team44Test Line45Test Factory45Test Valuation45Test FounderToGarage45Test PowerOnTest Seal37Test Opening36Test FirstWorkshopTest FounderProfileTest MovingCartonsTest WorkshopInteractionTest WorkshopEquipmentTest HomePlacementTest LayoutPresetsScenarios LayoutPresetsSerialization DesignSessionTest FoundryScenarios GpuEditionTest PairOrdersTest RelayPremiumTest BenchHeatTest RadioContinuityTest) do (
    cl.exe /nologo /utf-8 /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\Workflow%%T.obj" /Fe"Intermediate\Tests\Workflow%%T.exe" "Tests\%%T.cpp" /link kernel32.lib || exit /b 1
    "Intermediate\Tests\Workflow%%T.exe"
    if errorlevel 1 exit /b 1
    if not errorlevel 0 exit /b 1
    echo VERIFIED %%T
)
exit /b 0
:noCompiler
exit /b 2
