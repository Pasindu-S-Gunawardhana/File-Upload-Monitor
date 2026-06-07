# Architecture Documentation

## System Overview

File Upload Monitor is a layered system for detecting and logging unauthorized file uploads from Windows workstations. The system is organized into three progressive versions (Q1, Q2, Q3), each building upon the previous.

```
┌─────────────────────────────────────────────────────────────┐
│                     Windows System                           │
├─────────────────────────────────────────────────────────────┤
│  Network Stack     │ Process Management │ File System        │
│  (Winsock2)       │ (PSAPI, TLHelp32)  │ (Kernel API)       │
└─────────────────────────────────────────────────────────────┘
                            ▲
                            │
┌─────────────────────────────────────────────────────────────┐
│              File Upload Monitor Core                        │
├──────────────────────┬──────────────────────────────────────┤
│ Monitor Engine       │ Logger Module                         │
│ - Network Monitor    │ - Event Recording                     │
│ - Process Tracking   │ - Thread-Safe Logging                 │
│ - File Detection     │ - File I/O Management                 │
└──────────────────────┴──────────────────────────────────────┘
                            ▲
                            │
┌─────────────────────────────────────────────────────────────┐
│              Service Manager (Q3 Only)                       │
├─────────────────────────────────────────────────────────────┤
│ - Windows Service Interface                                  │
│ - Service Control Handler                                    │
│ - Auto-Start Configuration                                   │
│ - Continuous Background Operation                            │
└─────────────────────────────────────────────────────────────┘
```

## Module Design

### 1. Monitor Engine

**Responsibility:** Detect file uploads and network activities

**Components:**

```c
┌─────────────────────────────────────────┐
│      Monitor Engine                     │
├─────────────────────────────────────────┤
│ 1. Network Connection Monitor           │
│    - List active network connections    │
│    - Match connections to processes     │
│    - Extract remote IP/port             │
│                                         │
│ 2. Process Manager                      │
│    - Get process PID from connection    │
│    - Retrieve process executable name   │
│    - Filter known upload applications   │
│                                         │
│ 3. File Operation Detector              │
│    - Identify uploaded files            │
│    - Correlate file with network conn.  │
│    - Extract file path and size         │
└─────────────────────────────────────────┘
```

**Key Functions:**

```c
MonitorNetworkConnections()    // Main monitoring loop
GetProcessNameFromPID()         // PID → Process name
IsUploadProcess()               // Filter upload apps
GetProcessFileInfo()            // Get file details
```

**Data Flow:**

```
Start Monitor
    ↓
List Network Connections
    ↓
For Each Connection:
    ├─→ Get Process Information
    ├─→ Check if Upload App
    └─→ If Yes:
        ├─→ Get File Information
        ├─→ Format Event Data
        └─→ Log Event (to Logger)
    ↓
Repeat Every MONITOR_INTERVAL
```

### 2. Logger Module

**Responsibility:** Thread-safe event recording

**Components:**

```c
┌──────────────────────────────────────┐
│      Logger Module                   │
├──────────────────────────────────────┤
│ Logger Handle (LoggerHandle)         │
│  ├─ File Handle                      │
│  ├─ File Path                        │
│  ├─ Mutex (Thread Synchronization)   │
│  ├─ Event Counter                    │
│  └─ Bytes Counter                    │
│                                      │
│ Log Entry Structure                  │
│  ├─ Timestamp                        │
│  ├─ Process Information              │
│  ├─ Network Information              │
│  ├─ File Information                 │
│  └─ Data Transfer Size               │
└──────────────────────────────────────┘
```

**Key Functions:**

```c
LoggerInit()              // Initialize logger
LoggerClose()             // Shutdown logger
LoggerWrite()             // Write log entry (thread-safe)
LoggerWriteEvent()        // Log upload event
LoggerFlush()             // Force write to disk
LoggerPrintStats()        // Display statistics
```

**Thread Safety:**

```c
// Mutex protects file I/O
HANDLE hMutex = CreateMutexA(...);

WaitForSingleObject(hMutex, INFINITE);
// Critical section: file operations
fprintf(logger->fileHandle, ...);
ReleaseMutex(hMutex);
```

**Log Format:**

```
[YYYY-MM-DD HH:MM:SS] [LEVEL] Process: name | Remote: IP:port
[YYYY-MM-DD HH:MM:SS] [LEVEL] File: filename | Path: fullpath | Size: bytes
```

### 3. Service Manager (Q3 Only)

**Responsibility:** Windows service lifecycle management

**Components:**

```c
┌──────────────────────────────────────────┐
│      Service Manager                     │
├──────────────────────────────────────────┤
│ 1. Service Control Handler               │
│    - Receive control events              │
│    - STOP → Graceful shutdown            │
│    - PAUSE/CONTINUE                      │
│                                          │
│ 2. Service Main Thread                   │
│    - Run monitor loop                    │
│    - Listen for stop signals             │
│                                          │
│ 3. Service Entry Points                  │
│    - ServiceMain()                       │
│    - ServiceControlHandler()             │
│                                          │
│ 4. Service Installer Utility             │
│    - Install → Register service          │
│    - Uninstall → Deregister service      │
│    - Start/Stop → Control service        │
└──────────────────────────────────────────┘
```

**Service Architecture:**

```
Windows Service Control Manager (SCM)
            ↓
    SERVICE_MAIN_FUNCTION
            ↓
    ┌───────────────────────────┐
    │  ServiceMain()            │
    │  ├─ Initialize service    │
    │  ├─ Start worker thread   │
    │  └─ Monitor stop event    │
    └───────────────────────────┘
            ↓
    Register Control Handler
    ServiceControlHandler()
            ↓
    ┌───────────────────────────┐
    │  Worker Thread            │
    │  ├─ Monitor Loop          │
    │  └─ Continuous Logging    │
    └───────────────────────────┘
            ↓
    WaitForSingleObject(hStopEvent)
            ↓
    Stop Signal Received
            ↓
    Cleanup & Exit
```

**Service Installation:**

```c
ServiceInstaller.exe install "C:\path\to\FileUploadMonitorService.exe"
    ↓
OpenSCManager()
    ↓
CreateService()
    ├─ Service Name: FileUploadMonitorService
    ├─ Display Name: File Upload Monitor Service
    ├─ Type: SERVICE_WIN32_OWN_PROCESS
    ├─ Start Type: SERVICE_AUTO_START
    └─ Binary Path: C:\path\to\FileUploadMonitorService.exe
```

## Data Structures

### Upload Event

```c
typedef struct {
    time_t timestamp;           // Event time
    DWORD processId;            // Process ID
    char processName[256];      // Process executable name
    char remoteIp[256];         // Destination IP address
    unsigned short remotePort;  // Destination port
    __int64 bytesTransferred;   // Data transferred
    char fileName[MAX_PATH];    // Just the filename
    char filePath[MAX_PATH];    // Full file path
} LoggedUploadEvent;
```

### Logger Handle

```c
typedef struct {
    FILE* fileHandle;           // Open file pointer
    char filePath[MAX_LOG_PATH]; // Path to log file
    HANDLE hMutex;              // Thread synchronization
    unsigned long totalEvents;   // Counter
    unsigned long totalBytesLogged; // Statistics
} LoggerHandle;
```

## Control Flow

### Q1: Basic Monitoring

```
START
  ↓
Initialize logging
  ↓
┌─────────────────────────┐
│ MONITORING LOOP         │
│ Every MONITOR_INTERVAL  │
├─────────────────────────┤
│ 1. Get network conns    │
│ 2. For each connection: │
│    ├─ Get process name  │
│    ├─ Check if upload   │
│    └─ Print to console  │
│ 3. Sleep               │
└─────────────────────────┘
  ↓ (Repeat until Ctrl+C)
  ↓
Cleanup
  ↓
END
```

### Q2: Enhanced Logging

```
Q1 Flow + File Logging

┌─────────────────────────────┐
│ Enhanced Logging            │
├─────────────────────────────┤
│ 1. Open log file            │
│ 2. For each upload detected:│
│    ├─ Create event struct   │
│    ├─ Call LoggerWrite()    │
│    ├─ Write to console      │
│    └─ Write to file         │
│ 3. Thread-safe via mutex    │
└─────────────────────────────┘
```

### Q3: Service Mode

```
SERVICE_START
  ↓
ServiceMain()
  ├─ Create stop event
  ├─ Register control handler
  └─ Create worker thread
  ↓
ServiceControlHandler()
  └─ Listen for STOP signal
  ↓
Worker Thread Loop
  ├─ Initialize logger
  ├─ Check MONITOR_INTERVAL
  ├─ Execute monitoring
  ├─ Log all events
  └─ Loop until stop event
  ↓
Stop Event Received
  ├─ Cleanup logger
  ├─ Close log file
  └─ Exit thread
  ↓
SERVICE_END
```

## API Dependencies

### Windows APIs Used

**Network Monitoring:**
- `GetTcpTable2()` - List active TCP connections
- `GetTcp6Table2()` - IPv6 connections
- `GetExtendedTcpTable()` - Extended connection info

**Process Management:**
- `OpenProcess()` - Get process handle
- `GetModuleFileNameEx()` - Get process executable
- `GetProcessImageFileName()` - Get process path
- `CreateToolhelp32Snapshot()` - Enumerate processes

**Service Management:**
- `OpenSCManager()` - Connect to Service Control Manager
- `CreateService()` - Register service
- `StartServiceCtrlDispatcher()` - Service entry point
- `RegisterServiceCtrlHandler()` - Register control handler

**Synchronization:**
- `CreateMutex()` - Create synchronization mutex
- `WaitForSingleObject()` - Acquire mutex/wait for events
- `ReleaseMutex()` - Release mutex
- `CreateEvent()` - Create signaling event
- `SetEvent()` - Signal event

**File I/O:**
- `fopen()`, `fwrite()` - Basic file operations
- `CreateDirectoryA()` - Create log directory
- `GetSpecialFolderPath()` - Get system paths

### External Libraries

- **ws2_32.lib** - Windows Sockets API
- **iphlpapi.lib** - IP Helper API
- **psapi.lib** - Process Status API
- **kernel32.lib** - Windows Kernel API
- **advapi32.lib** - Advanced Windows API (services)

## Performance Characteristics

### Time Complexity

- Network monitoring: O(n) where n = active connections
- Process lookup: O(1) amortized
- Event logging: O(1) per event

### Space Complexity

- Memory: O(n) where n = events in buffer
- Disk: ~2KB per event average

### Monitoring Overhead

- CPU: 0-5% typical operation
- Memory: 15-30 MB
- Network: Negligible (metadata only)
- Disk I/O: Minimal, buffered writes

## Security Architecture

### Privilege Model

```
┌─────────────────────────┐
│ Administrator / SYSTEM  │ Required for:
├─────────────────────────┤ - Service installation
│ Monitor Access          │ - Process monitoring
├─────────────────────────┤ - Network access
│ File Access             │ - Log file writing
└─────────────────────────┘
```

### Data Protection

- Log files: NTFS encryption support
- Sensitive data: IP addresses, file paths
- Access control: SYSTEM + Administrators only

## Extension Points

### Adding New Monitoring Targets

```c
// Extend IsUploadProcess() to monitor additional apps
const char* uploadApps[] = {
    "chrome", "firefox", ..., "new_app", NULL
};
```

### Custom Event Processing

```c
// Add new event types in LogLevel enum
typedef enum {
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARNING,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_UPLOAD_EVENT,
    LOG_LEVEL_SUSPICIOUS_ACTIVITY  // NEW
} LogLevel;
```

### Log Rotation

```c
// Implement rotation in LoggerWrite()
if (filesize > MAX_LOG_SIZE) {
    rotate_log_file();
}
```

## Testing Architecture

### Unit Tests
- Process name retrieval
- IP address formatting
- Event logging

### Integration Tests
- Console monitoring workflow
- File logging functionality
- Service lifecycle

### System Tests
- End-to-end monitoring
- Service installation
- Multi-process scenarios

---

**Document Version:** 1.0  
**Last Updated:** 2025-12-09
