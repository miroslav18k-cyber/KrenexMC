@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0" || exit /b 1
set "CACHE=%LOCALAPPDATA%\KrenexDev"
set "BIN=%CACHE%\w64devkit\bin"
set "MZ=%CACHE%\miniz\miniz-3.0.2"
if /i not "%~2"=="reuse" (
    call ..\cpp\build.cmd "..\cpp\out\1.0\KrenexMC" "%~1" || exit /b 1
)
if not exist out mkdir out || exit /b 1
node ..\cpp\package.cjs || exit /b 1
set "PATH=%BIN%;%PATH%"
set FLAGS=-std=c++20 "-ffile-prefix-map=%USERPROFILE%=user" "-ffile-prefix-map=%CACHE%=deps" "-ffile-prefix-map=%~dp0=src/" -Os -s -static -municode -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -I"%CACHE%" -I"%MZ%"
set LIBS=-lbcrypt -lole32 -lshell32 -luuid -luser32 -lgdi32 -ladvapi32 -ldwmapi
set ZIP="%CACHE%\miniz.o" "%CACHE%\miniz_tdef.o" "%CACHE%\miniz_tinfl.o" "%CACHE%\miniz_zip.o"
node resources.cjs || exit /b 1
windres.exe -i out\Uninstall.rc -O coff -o out\uninstall.o || exit /b 1
g++.exe %FLAGS% -mwindows uninstall.cpp out\uninstall.o %LIBS% -o out\Uninstall.exe || exit /b 1
node resources.cjs bundle || exit /b 1
windres.exe -i out\KrenexMC-Setup.rc -O coff -o out\bundle.o || exit /b 1
g++.exe %FLAGS% -mwindows setup.cpp out\bundle.o %ZIP% %LIBS% -o out\KrenexMC-Native-Setup.exe || exit /b 1
if /i "%~1"=="test" (
    g++.exe %FLAGS% tests.cpp out\uninstall.o %ZIP% %LIBS% -o out\tests.exe || exit /b 1
    out\tests.exe || exit /b 1
)
echo Built "%CD%\out\KrenexMC-Native-Setup.exe"
