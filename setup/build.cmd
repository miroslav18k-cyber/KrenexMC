@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0" || exit /b 1
set "MODE=%~1"
if /i "%~1"=="audit" (
    set "MODE=test"
    set "KRENEX_OFFLINE_BUILD=1"
)
if /i not "%~2"=="reuse" (
    call ..\cpp\build.cmd "..\cpp\out\1.0\KrenexMC" "%MODE%" || exit /b 1
)
node ..\cpp\package.cjs || exit /b 1
node inno-build.cjs "%~1" || exit /b 1
echo Built "%CD%\out\KrenexMC-Setup.exe"
