@echo off
setlocal
set "POWERSHELL_TELEMETRY_OPTOUT=1"
set "OTEL_SDK_DISABLED=true"
set "VSCMD_SKIP_SENDTELEMETRY=1"
set "DOTNET_CLI_TELEMETRY_OPTOUT=1"
rem Resolve the interpreter before the isolated compiler environment replaces PATH.
set "visitPython="
for %%P in (python.exe) do set "visitPython=%%~$PATH:P"
if not defined visitPython (
    echo Python is required for the private visit test.
    exit /b 1
)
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
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\PowerOnTest.obj" /Fe"Intermediate\Tests\PowerOnTest.exe" "Tests\PowerOnTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\PowerOnTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\Seal37Test.obj" /Fe"Intermediate\Tests\Seal37Test.exe" "Tests\Seal37Test.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\Seal37Test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\Opening36Test.obj" /Fe"Intermediate\Tests\Opening36Test.exe" "Tests\Opening36Test.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\Opening36Test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\FirstWorkshopTest.obj" /Fe"Intermediate\Tests\FirstWorkshopTest.exe" "Tests\FirstWorkshopTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\FirstWorkshopTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\WorkshopEquipmentTest.obj" /Fe"Intermediate\Tests\WorkshopEquipmentTest.exe" "Tests\WorkshopEquipmentTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\WorkshopEquipmentTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\DesignSessionTest.obj" /Fe"Intermediate\Tests\DesignSessionTest.exe" "Tests\DesignSessionTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\DesignSessionTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\PairOrdersTest.obj" /Fe"Intermediate\Tests\PairOrdersTest.exe" "Tests\PairOrdersTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\PairOrdersTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\ModularBayTest.obj" /Fe"Intermediate\Tests\ModularBayTest.exe" "Tests\ModularBayTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\ModularBayTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\FounderModelTest.obj" /Fe"Intermediate\Tests\FounderModelTest.exe" "Tests\FounderModelTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\FounderModelTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\VisualResearchTest.obj" /Fe"Intermediate\Tests\VisualResearchTest.exe" "Tests\VisualResearchTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\VisualResearchTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\WorkshopInteractionTest.obj" /Fe"Intermediate\Tests\WorkshopInteractionTest.exe" "Tests\WorkshopInteractionTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\WorkshopInteractionTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\EntertainmentTest.obj" /Fe"Intermediate\Tests\EntertainmentTest.exe" "Tests\EntertainmentTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\EntertainmentTest.exe"
if not "%errorlevel%"=="0" exit /b 1
for %%T in (RainContact54 RelayDiagnostics39Test Story51Offers Buyer39Test BenchFault47Test Jules47Test LocalNews47Test LateShift47Test BenchFeel39Test FoundryScenarios GpuEditionTest FounderProfileTest MovingCartonsTest HomePlacementTest RelayPremiumTest LayoutPresetsScenarios LayoutPresetsSerialization AfterHoursSpeedTest AfterHoursWaterTest AfterHoursStrategyTest AfterHoursTest AfterHoursAimTest AfterHoursBoardTest AfterHoursLeisureTest AfterHoursReefTest AfterHoursComedyTest AfterHoursSportsTest RadioContinuityTest BenchHeatTest CoffeeProfileTest CookingToastTest SecondSpinTest CourtRoundsTest AlbumLensTest AfterHoursCardsTest AfterHoursPaperTest AfterHoursTankTest AfterHoursHouseTest AfterHoursStudioTest) do (
    cl.exe /nologo /utf-8 /W4 /WX /std:c++20 /EHsc /I"Source\Vectra" /Fo"Intermediate\Tests\%%T.obj" /Fe"Intermediate\Tests\%%T.exe" "Tests\%%T.cpp" /link kernel32.lib || exit /b 1
    "Intermediate\Tests\%%T.exe" || exit /b 1
    echo PASS %%T
)
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Design\Prototype" /Fo"Intermediate\Tests\GarageOrderTest.obj" /Fe"Intermediate\Tests\GarageOrderTest.exe" "Tests\GarageOrderTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\GarageOrderTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Design\Prototype" /Fo"Intermediate\Tests\CoopAdmissionTest.obj" /Fe"Intermediate\Tests\CoopAdmissionTest.exe" "Tests\CoopAdmissionTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\CoopAdmissionTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Design\Prototype" /Fo"Intermediate\Tests\CoopWorkshopTest.obj" /Fe"Intermediate\Tests\CoopWorkshopTest.exe" "Tests\CoopWorkshopTest.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"Intermediate\Tests\CoopWorkshopTest.exe"
if not "%errorlevel%"=="0" exit /b 1
cl.exe /nologo /W4 /WX /std:c++20 /EHsc /I"Design\Prototype" /I"Source\Vectra" /Fo"Intermediate\Tests\WorkshopHost.obj" /Fe"Intermediate\Tests\WorkshopHost.exe" "Tests\WorkshopHost.cpp" /link kernel32.lib
if not "%errorlevel%"=="0" exit /b 1
"%visitPython%" -I -B "Tests\PrivateVisit.py"
set "result=%errorlevel%"
popd
exit /b %result%
:noCompiler
echo Install C++ x64 build tools and the Windows SDK through Visual Studio Installer.
popd
exit /b 2
