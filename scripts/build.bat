@echo off
REM ==================================================
REM File Upload Monitor - Build Script
REM ==================================================

setlocal enabledelayedexpansion

echo.
echo ===== File Upload Monitor Build Script =====
echo.

REM Check if build directory exists
if not exist "build" (
    echo Creating build directory...
    mkdir build
)

cd build

REM Check if CMake is installed
where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo ERROR: CMake not found. Please install CMake.
    echo Download from: https://cmake.org/download/
    pause
    exit /b 1
)

echo Configuring with CMake...
cmake -G "Visual Studio 16 2019" -A x64 ..

if %errorlevel% neq 0 (
    echo ERROR: CMake configuration failed
    cd ..
    pause
    exit /b 1
)

echo.
echo Building Release version...
cmake --build . --config Release

if %errorlevel% neq 0 (
    echo ERROR: Build failed
    cd ..
    pause
    exit /b 1
)

echo.
echo ===== Build Complete =====
echo.
echo Executables are in: build\bin\Release\
echo.
echo Available tools:
echo   - upload_monitor.exe        (Q1: Basic monitoring)
echo   - upload_monitor_q2.exe     (Q2: File logging)
echo   - FileUploadMonitorService.exe (Q3: Service)
echo   - ServiceInstaller.exe      (Q3: Service installer)
echo.

cd ..
pause
