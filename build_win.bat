@echo off
setlocal EnableExtensions
REM Build script for Windows

echo =========================================
echo Building xp2gdl90 for Windows
echo =========================================

REM Change to script directory
cd /d "%~dp0"

REM Create build directory if it doesn't exist
if not exist "build" (
    echo Creating build directory...
    mkdir build
)

cd build

REM Resolve CMake executable
set "CMAKE_EXE=cmake"
where cmake >nul 2>&1
if %errorlevel% neq 0 (
    if exist "%ProgramFiles%\CMake\bin\cmake.exe" (
        set "CMAKE_EXE=%ProgramFiles%\CMake\bin\cmake.exe"
    ) else (
        echo.
        echo [ERROR] CMake is not installed or not on PATH.
        echo Install with:
        echo   winget install --id Kitware.CMake -e --source winget
        exit /b 1
    )
)

REM Resolve Visual Studio instance with VC toolchain installed
set "VS_INSTANCE="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_INSTANCE=%%I"
)

if not defined VS_INSTANCE (
    echo.
    echo [ERROR] No Visual Studio 2022 instance with C++ compiler tools was found.
    echo Your Build Tools install may be incomplete.
    echo Repair/install with:
    echo   winget install --id Microsoft.VisualStudio.2022.BuildTools -e --source winget --force --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
    exit /b 1
)

REM Configure with CMake
echo.
echo Configuring with CMake...
"%CMAKE_EXE%" .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_GENERATOR_INSTANCE="%VS_INSTANCE%"

if %errorlevel% neq 0 (
    echo.
    echo [ERROR] Configuration failed!
    exit /b 1
)

REM Build the plugin
echo.
echo Building plugin...
"%CMAKE_EXE%" --build . --config Release

if %errorlevel% neq 0 (
    echo.
    echo [ERROR] Build failed!
    exit /b 1
)

echo.
echo =========================================
echo [SUCCESS] Build successful!
echo =========================================
echo Output: build\Release\win.xpl
echo.
echo To install the plugin, copy the following to your X-Plane\Resources\plugins\ directory:
echo   - build\Release\win.xpl
echo   - (settings saved at runtime to Output\preferences\xp2gdl90.json)
echo =========================================

pause
