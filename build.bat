@echo off
rem ===========================================================================
rem  CodeEditor build script (Windows / MSVC + Ninja)
rem  Usage: build.bat [Release^|Debug]   (default: Release)
rem
rem  Why Ninja instead of the "Visual Studio 17 2022" generator?
rem   - VS2022 is installed at a non-default path (C:\VS2022) on this machine.
rem   - CMake's VS generator probes VS / Windows SDK through the registry
rem     (reg.exe). In a restricted environment (e.g. an automation sandbox)
rem     where reg.exe is blocked, configuration fails with
rem     "The CXX compiler identification is unknown / No CMAKE_CXX_COMPILER".
rem   - Using Ninja + a manually constructed MSVC environment (INCLUDE/LIB/PATH)
rem     avoids the registry entirely and builds reliably.
rem
rem  If your VS / Windows SDK versions differ, edit VSDIR / VCVER / SDKVER.
rem  (VCVER  = %VSDIR%\VC\Tools\MSVC\<ver>
rem   SDKVER = C:\Program Files (x86)\Windows Kits\10\Include\<ver>)
rem
rem  NOTE: keep this file ASCII-only. cmd.exe reads .bat using the OEM code
rem  page; non-ASCII characters corrupt parsing (especially "^" continuations).
rem ===========================================================================
setlocal
cd /d "%~dp0"

set CONFIG=%1
if "%CONFIG%"=="" set CONFIG=Release

set VSDIR=C:\VS2022
set VCVER=14.44.35207
set SDKROOT=C:\Program Files (x86)\Windows Kits\10
set SDKVER=10.0.26100.0
set NINJADIR=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja

if not exist "%VSDIR%\VC\Tools\MSVC\%VCVER%\bin\Hostx64\x64\cl.exe" (
    echo [ERROR] MSVC compiler not found: %VSDIR%\VC\Tools\MSVC\%VCVER%
    echo         Edit VSDIR / VCVER in build.bat.
    exit /b 1
)
if not exist "soui4\CMakeLists.txt" (
    echo [ERROR] soui4 is missing.
    echo         Run: git clone https://gitee.com/setoutsoft/soui4.git soui4
    echo         Then init swinx submodule inside soui4.
    exit /b 1
)

rem ---- Construct MSVC environment (ATL/MFC included: SOUI4 smiley needs atlbase.h) ----
set "PATH=%VSDIR%\VC\Tools\MSVC\%VCVER%\bin\Hostx64\x64;%SDKROOT%\bin\%SDKVER%\x64;%NINJADIR%;%PATH%"
set "INCLUDE=%VSDIR%\VC\Tools\MSVC\%VCVER%\include;%VSDIR%\VC\Tools\MSVC\%VCVER%\atlmfc\include;%SDKROOT%\Include\%SDKVER%\ucrt;%SDKROOT%\Include\%SDKVER%\um;%SDKROOT%\Include\%SDKVER%\shared;%SDKROOT%\Include\%SDKVER%\winrt"
set "LIB=%VSDIR%\VC\Tools\MSVC\%VCVER%\lib\x64;%VSDIR%\VC\Tools\MSVC\%VCVER%\atlmfc\lib\x64;%SDKROOT%\Lib\%SDKVER%\ucrt\x64;%SDKROOT%\Lib\%SDKVER%\um\x64"

if not exist build mkdir build

echo [1/2] Configure (Ninja, %CONFIG%) ...
rem Compiler paths use forward slashes: backslashes are parsed as CMake escapes (e.g. \V).
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=%CONFIG% ^
    -DCMAKE_C_COMPILER="C:/VS2022/VC/Tools/MSVC/%VCVER%/bin/Hostx64/x64/cl.exe" ^
    -DCMAKE_CXX_COMPILER="C:/VS2022/VC/Tools/MSVC/%VCVER%/bin/Hostx64/x64/cl.exe" ^
    -DCMAKE_C_FLAGS="/FS" -DCMAKE_CXX_FLAGS="/FS"
if errorlevel 1 (
    echo [ERROR] Configure failed.
    exit /b 1
)

echo [2/2] Build (%CONFIG%) ... first build compiles all of SOUI4, may take a while.
cmake --build build --target CodeEditor -j 8
if errorlevel 1 (
    echo [ERROR] Build failed.
    exit /b 1
)

echo.
echo   Done: %CD%\build\bin\CodeEditor.exe
echo   (Ninja is single-config: Debug/Release share this path; switching reconfigures.)
echo.
endlocal
