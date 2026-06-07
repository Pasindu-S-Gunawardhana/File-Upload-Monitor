@echo off
REM ==================================================
REM File Upload Monitor - Manual Compilation Script
REM (For environments without CMake)
REM ==================================================

setlocal enabledelayedexpansion

echo.
echo ===== File Upload Monitor - Manual Compile =====
echo.

REM Check if cl.exe is available
where cl.exe >nul 2>nul
if %errorlevel% neq 0 (
    echo ERROR: Visual Studio compiler (cl.exe) not found
    echo Please run this from Developer Command Prompt
    echo Or install Visual Studio Build Tools
    pause
    exit /b 1
)

REM Create output directory
if not exist "build\bin\Release" mkdir build\bin\Release

cd src

echo Compiling Q1: upload_monitor.exe...
cl /W4 /O2 /D_CRT_SECURE_NO_WARNINGS upload_monitor.c ^
   /link ws2_32.lib iphlpapi.lib psapi.lib kernel32.lib advapi32.lib ^
   /OUT:..\build\bin\Release\upload_monitor.exe

if %errorlevel% neq 0 (
    echo ERROR: Q1 compilation failed
    cd ..
    pause
    exit /b 1
)

echo.
echo Compiling Q2: upload_monitor_q2.exe...
cl /W4 /O2 /D_CRT_SECURE_NO_WARNINGS /I..\include ^
   upload_logger.c upload_monitor_q2.c ^
   /link ws2_32.lib iphlpapi.lib psapi.lib kernel32.lib advapi32.lib ^
   /OUT:..\build\bin\Release\upload_monitor_q2.exe

if %errorlevel% neq 0 (
    echo ERROR: Q2 compilation failed
    cd ..
    pause
    exit /b 1
)

echo.
echo Compiling Q3: FileUploadMonitorService.exe...
cl /W4 /O2 /D_CRT_SECURE_NO_WARNINGS /I..\include ^
   upload_logger.c FileUploadMonitorService.c ^
   /link ws2_32.lib iphlpapi.lib psapi.lib kernel32.lib advapi32.lib ^
   /OUT:..\build\bin\Release\FileUploadMonitorService.exe

if %errorlevel% neq 0 (
    echo ERROR: Q3 compilation failed
    cd ..
    pause
    exit /b 1
)

echo.
echo Compiling ServiceInstaller.exe...
cl /W4 /O2 /D_CRT_SECURE_NO_WARNINGS ^
   ServiceInstaller.c ^
   /link advapi32.lib kernel32.lib ^
   /OUT:..\build\bin\Release\ServiceInstaller.exe

if %errorlevel% neq 0 (
    echo ERROR: ServiceInstaller compilation failed
    cd ..
    pause
    exit /b 1
)

cd ..

echo.
echo ===== Compilation Complete =====
echo.
echo Executables created in: build\bin\Release\
echo.
echo Next steps:
echo 1. To run Q1: build\bin\Release\upload_monitor.exe
echo 2. To run Q2: build\bin\Release\upload_monitor_q2.exe
echo 3. To install service:
echo    ServiceInstaller.exe install "full_path_to_FileUploadMonitorService.exe"
echo.

pause
