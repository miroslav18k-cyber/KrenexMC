@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "SRC=%~dp0"
set "CACHE=%LOCALAPPDATA%\KrenexDev"
set "OUT=%SRC%out\1.0\KrenexMC"
if not "%~1"=="" set "OUT=%~f1"
if not exist "%CACHE%" mkdir "%CACHE%" || exit /b 1
if not exist "%OUT%\assets" mkdir "%OUT%\assets" || exit /b 1
set "BIN=%CACHE%\w64devkit\bin"
set "MZ=%CACHE%\miniz\miniz-3.0.2"
set "SDK=%CACHE%\webview2\build\native"
if not exist "%BIN%\g++.exe" (
    if defined KRENEX_OFFLINE_BUILD exit /b 1
    call :fetch verified.exe https://github.com/skeeto/w64devkit/releases/download/v2.12.1/w64devkit-x64-2.12.1.7z.exe 4b83a2d99084cd47a63d7845cfcf6cb21423a2b941ef59f7b17d152d82e3333a || exit /b 1
    "%CACHE%\verified.exe" -y "-o%CACHE%" || exit /b 1
)
call :fetch webview2.zip https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.2903.40/microsoft.web.webview2.1.0.2903.40.nupkg ef128016dd1e51c59178c827ed5b8aa3322c57afa8675d930f8109505542ad74 || exit /b 1
call :fetch miniz.zip https://codeload.github.com/richgel999/miniz/zip/refs/tags/3.0.2 1b4fac7144a64d8d26c4642c25bd5b237599071eaf7c12fc6eaff294af31e931 || exit /b 1
call :fetch json.hpp https://raw.githubusercontent.com/nlohmann/json/v3.12.0/single_include/nlohmann/json.hpp aaf127c04cb31c406e5b04a63f1ae89369fccde6d8fa7cdda1ed4f32dfc5de63 || exit /b 1
call :fetch json-license.txt https://raw.githubusercontent.com/nlohmann/json/v3.12.0/LICENSE.MIT 46a65cffd1ea955132d95a8dd921640714a8d6b537d2e4e482d31145ae95b603 || exit /b 1
for %%a in (webview2 miniz) do (
    if not exist "%CACHE%\%%a" mkdir "%CACHE%\%%a" || exit /b 1
    tar.exe -xf "%CACHE%\%%a.zip" -C "%CACHE%\%%a" || exit /b 1
)
> "%MZ%\miniz_export.h" echo #define MINIZ_EXPORT
for %%a in (miniz miniz_tdef miniz_tinfl miniz_zip) do (
    "%BIN%\gcc.exe" "-ffile-prefix-map=%USERPROFILE%=user" "-ffile-prefix-map=%CACHE%=deps" "-ffile-prefix-map=%~dp0=src/" -O2 -c "%MZ%\%%a.c" -o "%CACHE%\%%a.o" || exit /b 1
)
set FLAGS=-std=c++20 "-ffile-prefix-map=%USERPROFILE%=user" "-ffile-prefix-map=%CACHE%=deps" "-ffile-prefix-map=%~dp0=src/" -Os -s -static -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -I"%CACHE%" -I"%MZ%" -I"%SDK%\include"
powershell.exe -NoProfile -Command "$repo=$env:KRENEX_GITHUB_REPOSITORY; if (!$repo -and $env:GITHUB_ACTIONS -eq 'true') {$repo=$env:GITHUB_REPOSITORY}; $def=''; if ($repo) {if ($repo -cnotmatch '^[a-zA-Z0-9][a-zA-Z0-9-]{0,38}/[a-zA-Z0-9_-]{1,100}$') {exit 1}; $def='#define KRENEX_BUILD_REPO '+[char]34+$repo+[char]34}; [IO.File]::WriteAllText((Join-Path $env:CACHE 'krenex-repo.hpp'),$def)" || exit /b 1
set FLAGS=%FLAGS% -include "%CACHE%\krenex-repo.hpp"
set LIBS="%CACHE%\miniz.o" "%CACHE%\miniz_tdef.o" "%CACHE%\miniz_tinfl.o" "%CACHE%\miniz_zip.o" -lbcrypt -lcrypt32 -lwinhttp -lshlwapi -lole32 -lshell32 -luuid -luser32 -lgdi32
if /I "%~2"=="test" (
    "%BIN%\g++.exe" %FLAGS% "%SRC%tests.cpp" %LIBS% -o "%CACHE%\test-suite.exe" || exit /b 1
    "%CACHE%\test-suite.exe" || exit /b 1
)
"%BIN%\windres.exe" --include-dir "%SRC%." -i "%SRC%KrenexMC.rc" -O coff -o "%CACHE%\KrenexMC.res.o" || exit /b 1
"%BIN%\g++.exe" %FLAGS% -municode -mwindows "%SRC%main.cpp" "%CACHE%\KrenexMC.res.o" %LIBS% -ldwmapi -o "%OUT%\KrenexMC.exe" || exit /b 1
if /I "%~2"=="test" (
    "%BIN%\g++.exe" %FLAGS% -municode "%SRC%frame-tests.cpp" "%CACHE%\KrenexMC.res.o" -luser32 -lgdi32 -ldwmapi -o "%CACHE%\frame-tests.exe" || exit /b 1
    "%CACHE%\frame-tests.exe" "%OUT%\KrenexMC.exe" || exit /b 1
)
powershell.exe -NoProfile -Command "$html=[IO.File]::ReadAllText((Join-Path $env:SRC '../index.html')); $tag='<script defer src='+[char]34+'launcher.js'+[char]34+'></script>'; if (!$html.Contains($tag)) {exit 1}; $html=$html.Replace($tag,$tag.Replace('launcher.js','bridge.js')+[Environment]::NewLine+'    '+$tag); [IO.File]::WriteAllText((Join-Path $env:OUT 'index.html'),$html)" || exit /b 1
for %%a in (dawn.png night.png hero.png jersey.ttf jersey-OFL.txt rubik.ttf rubik-OFL.txt) do (
    copy /y "%SRC%..\assets\%%a" "%OUT%\assets\" >nul || exit /b 1
)
for %%f in ("%SRC%bridge.js" "%SRC%..\launcher.js" "%SRC%..\launcher.css" "%SDK%\x64\WebView2Loader.dll") do (
    copy /y "%%~f" "%OUT%\" >nul || exit /b 1
)
copy /y "%SRC%..\LICENSE" "%OUT%\LICENSE.txt" >nul || exit /b 1
copy /y "%CACHE%\webview2\LICENSE.txt" "%OUT%\webview2-LICENSE.txt" >nul || exit /b 1
copy /y "%CACHE%\webview2\NOTICE.txt" "%OUT%\webview2-NOTICE.txt" >nul || exit /b 1
copy /y "%CACHE%\w64devkit\COPYING.MinGW-w64-runtime.txt" "%OUT%\" >nul || exit /b 1
copy /y "%CACHE%\json-license.txt" "%OUT%\json-LICENSE.txt" >nul || exit /b 1
copy /y "%MZ%\LICENSE" "%OUT%\miniz-LICENSE.txt" >nul || exit /b 1
echo Built "%OUT%\KrenexMC.exe"
exit /b 0

:fetch
if not exist "%CACHE%\%~1" (
    if defined KRENEX_OFFLINE_BUILD exit /b 1
    curl.exe --fail --location --proto =https --proto-redir =https --retry 2 -o "%CACHE%\%~1" "%~2" || exit /b 1
)
certutil.exe -hashfile "%CACHE%\%~1" SHA256 | findstr.exe /i /c:"%~3" >nul
if errorlevel 1 (
    echo SHA256 mismatch for %~1
    exit /b 1
)
exit /b 0
