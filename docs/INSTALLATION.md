# Installation Guide

## System Requirements

- **OS:** Windows 7 SP1, Windows 8, Windows 8.1, Windows 10, Windows 11
- **Architecture:** x86 or x64
- **RAM:** Minimum 2 GB
- **Disk Space:** 50 MB for installation
- **Administrator Rights:** Required for service installation

## Prerequisites

### Required Software

1. **C Compiler:**
   - Visual Studio 2015 or later, OR
   - MinGW-w64, OR
   - Clang/LLVM

2. **Build System:**
   - CMake 3.10 or later (recommended)
   - OR Visual Studio IDE

3. **Windows SDK:** (if not included with Visual Studio)

### Installation Steps

#### Step 1: Install Build Tools

**Option A: Visual Studio Community (Recommended)**
1. Download from [visualstudio.microsoft.com](https://visualstudio.microsoft.com/downloads/)
2. Run the installer
3. Select "Desktop development with C++"
4. Complete installation

**Option B: Build Tools for Visual Studio**
1. Download from [Visual Studio Build Tools](https://visualstudio.microsoft.com/downloads/)
2. Run installer and select C++ development tools
3. Complete installation

**Option C: MinGW-w64**
1. Download from [mingw-w64.org](https://www.mingw-w64.org/)
2. Extract to a suitable location (e.g., `C:\mingw64`)
3. Add to system PATH

#### Step 2: Install CMake

1. Download from [cmake.org](https://cmake.org/download/)
2. Run installer (recommended: "Add CMake to system PATH")
3. Verify installation:
   ```cmd
   cmake --version
   ```

#### Step 3: Clone Repository

```bash
git clone https://github.com/yourusername/FileUploadMonitor.git
cd FileUploadMonitor
```

## Building the Project

### Method 1: CMake + Visual Studio (Recommended)

```bash
# Create build directory
mkdir build
cd build

# Generate Visual Studio project files
cmake -G "Visual Studio 16 2019" -A x64 ..

# Build
cmake --build . --config Release

# Binaries are in: build\bin\Release\
```

### Method 2: CMake + Visual Studio (Command Line)

```bash
cd build
cmake --build . --config Release
```

### Method 3: Build Script

Windows batch script provided:

```bash
scripts\build.bat
```

The script will:
- Create build directory
- Configure with CMake
- Compile all targets
- Place executables in `build\bin\`

### Method 4: Manual Compilation (MSVC)

Open "Developer Command Prompt for Visual Studio":

```cmd
cd src

# Q1: Basic Monitor
cl /W4 /O2 upload_monitor.c /link ws2_32.lib iphlpapi.lib psapi.lib kernel32.lib advapi32.lib /OUT:..\build\upload_monitor.exe

# Q2: Enhanced Logger
cl /W4 /O2 upload_logger.c upload_monitor_q2.c /I..\include /link ws2_32.lib iphlpapi.lib psapi.lib kernel32.lib advapi32.lib /OUT:..\build\upload_monitor_q2.exe

# Q3: Service
cl /W4 /O2 upload_logger.c FileUploadMonitorService.c /I..\include /link ws2_32.lib iphlpapi.lib psapi.lib kernel32.lib advapi32.lib /OUT:..\build\FileUploadMonitorService.exe

# Service Installer
cl /W4 /O2 ServiceInstaller.c /link advapi32.lib kernel32.lib /OUT:..\build\ServiceInstaller.exe
```

## Installation as Console Application

### Q1: Basic Monitor (No Logging)

```bash
cd build\bin\Release
.\upload_monitor.exe
```

Output appears directly in the console.

### Q2: Monitor with File Logging

```bash
cd build\bin\Release
.\upload_monitor_q2.exe
```

Logs are written to `upload_monitor_detailed.log` in the current directory.

To view logs:
```bash
type upload_monitor_detailed.log
```

## Installation as Windows Service (Q3)

### Prerequisites for Service Installation

- Administrator Command Prompt
- Compiled `FileUploadMonitorService.exe` and `ServiceInstaller.exe`

### Installation Steps

1. **Open Command Prompt as Administrator**
   - Right-click Command Prompt or PowerShell
   - Select "Run as Administrator"

2. **Navigate to build directory**
   ```bash
   cd "C:\Path\To\FileUploadMonitor\build\bin\Release"
   ```

3. **Install the service**
   ```bash
   ServiceInstaller.exe install "C:\Path\To\FileUploadMonitor\build\bin\Release\FileUploadMonitorService.exe"
   ```

4. **Start the service**
   ```bash
   ServiceInstaller.exe start
   ```

5. **Verify installation**
   ```bash
   ServiceInstaller.exe status
   ```

### Service Verification

Check in Windows Services Manager:

```bash
# Open Services Manager
services.msc

# Look for: "File Upload Monitor Service"
```

Or via PowerShell:

```powershell
Get-Service FileUploadMonitorService
```

### Accessing Service Logs

Log files are stored in:
```
C:\ProgramData\FileUploadMonitor\upload_activity.log
```

View in command prompt:
```bash
type "C:\ProgramData\FileUploadMonitor\upload_activity.log"
```

Or follow in real-time (PowerShell):
```powershell
Get-Content "C:\ProgramData\FileUploadMonitor\upload_activity.log" -Wait
```

## Uninstallation

### Remove Console Application

Simply delete the executable files:
```bash
cd build\bin\Release
del upload_monitor.exe upload_monitor_q2.exe
```

### Remove Windows Service

**Administrator Command Prompt:**

```bash
cd "C:\Path\To\FileUploadMonitor\build\bin\Release"

# Stop the service
ServiceInstaller.exe stop

# Uninstall the service
ServiceInstaller.exe uninstall
```

Verify removal:
```bash
services.msc  # Should no longer appear
```

## Troubleshooting

### Issue: CMake not found

**Solution:**
```bash
# Add CMake to PATH manually
set PATH=%PATH%;C:\Program Files\CMake\bin

# Or reinstall CMake with "Add to PATH" option
```

### Issue: Visual Studio not found

**Solution:**
```bash
# Use MinGW or Build Tools instead
cmake -G "MinGW Makefiles" ..

# Or specify Visual Studio version explicitly
cmake -G "Visual Studio 16 2019" ..
```

### Issue: Cannot open include file 'windows.h'

**Solution:**
- Install Windows SDK via Visual Studio installer
- Or use Visual Studio Build Tools with C++ development kit

### Issue: Service fails to start

**Solution:**

1. Check service log:
   ```bash
   type "C:\ProgramData\FileUploadMonitor\upload_activity.log"
   ```

2. Check Windows Event Viewer:
   - Open Event Viewer
   - Navigate to Windows Logs > System
   - Look for errors from "FileUploadMonitorService"

3. Verify executable path:
   ```bash
   ServiceInstaller.exe status
   ```

4. Check file permissions:
   - Ensure `C:\ProgramData\FileUploadMonitor\` exists
   - Grant SYSTEM full control permissions

### Issue: Permission denied on log file

**Solution:**

Create log directory with proper permissions:

```bash
# Create directory
mkdir "C:\ProgramData\FileUploadMonitor"

# Set permissions (Administrator Command Prompt)
icacls "C:\ProgramData\FileUploadMonitor" /grant:r SYSTEM:(F) /T
icacls "C:\ProgramData\FileUploadMonitor" /grant:r Administrators:(F) /T
```

### Issue: High memory usage

**Solution:**

1. Reduce monitoring interval (in source code):
   ```c
   #define MONITOR_INTERVAL 5000  // Increase from 3000
   ```

2. Recompile and reinstall

3. Restart service

## Security Considerations

⚠️ **Important Security Notes:**

1. **Run as SYSTEM:** Service runs with SYSTEM privileges
2. **Log File Access:** Restrict access to log files
3. **Service Executable:** Keep in secure location
4. **Audit Logging:** Enable Windows audit logging

### Set Secure Permissions

```bash
# Set restrictive permissions on log directory
icacls "C:\ProgramData\FileUploadMonitor" /inheritance:r /grant:r SYSTEM:(F) /grant:r Administrators:(F)
```

## Performance Optimization

For large deployments:

1. **Increase monitoring interval:**
   ```c
   #define MONITOR_INTERVAL 5000  // 5 seconds instead of 3
   ```

2. **Implement log rotation:**
   - Archive logs after 100 MB
   - Delete logs older than 30 days

3. **Filter specific processes:**
   - Modify `IsUploadProcess()` function
   - Monitor only critical applications

## Support

- **Issues:** [GitHub Issues](https://github.com/yourusername/FileUploadMonitor/issues)
- **Documentation:** See [README.md](../README.md) and [USAGE.md](USAGE.md)
- **License:** [MIT License](../LICENSE)

---

Last Updated: 2025-12-09
