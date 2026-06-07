@echo off
REM ==================================================
REM File Upload Monitor - Service Installation Script
REM ==================================================

REM Check if running as administrator
net session >nul 2>nul
if %errorlevel% neq 0 (
    echo ERROR: This script must be run as Administrator
    echo Please run Command Prompt as Administrator and try again
    pause
    exit /b 1
)

setlocal enabledelayedexpansion

echo.
echo ===== File Upload Monitor - Service Management =====
echo.

if "%1"=="" (
    goto usage
)

if /i "%1"=="install" (
    if "%2"=="" (
        echo ERROR: Service path not provided
        echo Usage: install_service.bat install "C:\path\to\FileUploadMonitorService.exe"
        pause
        exit /b 1
    )
    
    echo Installing service with path: %2
    ServiceInstaller.exe install "%2"
    pause
    exit /b %errorlevel%
)

if /i "%1"=="start" (
    echo Starting service...
    ServiceInstaller.exe start
    pause
    exit /b %errorlevel%
)

if /i "%1"=="stop" (
    echo Stopping service...
    ServiceInstaller.exe stop
    pause
    exit /b %errorlevel%
)

if /i "%1"=="uninstall" (
    echo Uninstalling service...
    ServiceInstaller.exe stop
    timeout /t 2 /nobreak
    ServiceInstaller.exe uninstall
    pause
    exit /b %errorlevel%
)

if /i "%1"=="status" (
    ServiceInstaller.exe status
    pause
    exit /b %errorlevel%
)

:usage
echo Usage:
echo   install_service.bat install "C:\path\to\FileUploadMonitorService.exe"
echo   install_service.bat start
echo   install_service.bat stop
echo   install_service.bat uninstall
echo   install_service.bat status
echo.
echo Examples:
echo   install_service.bat install "C:\Program Files\FileUploadMonitor\FileUploadMonitorService.exe"
echo   install_service.bat start
echo   install_service.bat status
echo.
pause
