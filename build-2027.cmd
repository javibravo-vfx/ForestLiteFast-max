@echo off
setlocal
cd /d "%~dp0"
if not "%~1"=="" set "MAXSDK_ROOT=%~1"
if not defined MAXSDK_ROOT set "MAXSDK_ROOT=C:\Program Files\Autodesk\3ds Max 2027 SDK\maxsdk"
if not exist "%MAXSDK_ROOT%\include\max.h" set /p "MAXSDK_ROOT=Max 2027 maxsdk folder (without quotes): "
cmake -S . -B build2027 -G "Visual Studio 17 2022" -A x64 -T v143 "-DMAXSDK_ROOT=%MAXSDK_ROOT%" > build.log 2>&1 || goto fail
cmake --build build2027 --config Release --parallel >> build.log 2>&1 || goto fail
build2027\Release\check_forest.exe >> build.log 2>&1 || goto fail
type build.log
echo Ready: build2027\Release\ForestLiteFast.dlo
pause
exit /b 0
:fail
type build.log
echo See build.log
pause
exit /b 1
