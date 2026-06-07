# Usage Guide

## Quick Start

### Console Mode

#### Q1: Basic Monitoring

```bash
cd build\bin\Release
upload_monitor.exe
```

**Output:**
```
[2025-12-09 16:43:10] INFO: Monitor started
[2025-12-09 16:43:12] UPLOAD: Process: chrome.exe | Remote: 142.251.41.14:443
[2025-12-09 16:43:15] UPLOAD: Process: outlook.exe | Remote: 13.107.42.14:443
```

#### Q2: Monitoring with File Logging

```bash
cd build\bin\Release
upload_monitor_q2.exe
```

**Output:**
- Console display (same as Q1)
- File logging to `upload_monitor_detailed.log`

**View logs:**
```bash
type upload_monitor_detailed.log
```

#### Q3: Service Mode

```bash
# Already running as Windows service
# View status
ServiceInstaller.exe status

# View logs
type "C:\ProgramData\FileUploadMonitor\upload_activity.log"
```

## Detailed Usage

### Running Console Applications

#### Starting the Monitor

```bash
upload_monitor.exe
```

**Console Window:**
- Real-time monitoring display
- Upload events shown immediately
- Press `Ctrl+C` to stop

#### Stopping the Monitor

Press `Ctrl+C` in the console window to gracefully stop monitoring.

### Log File Analysis

#### Q2: Console Logs

Log file: `upload_monitor_detailed.log`

**Format:**
```
[YYYY-MM-DD HH:MM:SS] [LEVEL] Message
[2025-12-09 16:43:10] [INFO] Monitor started
[2025-12-09 16:43:12] [UPLOAD] Process: chrome.exe | Remote: 142.251.41.14:443
```

#### Q3: Service Logs

Log file: `C:\ProgramData\FileUploadMonitor\upload_activity.log`

**View logs:**
```bash
# View all logs
type "C:\ProgramData\FileUploadMonitor\upload_activity.log"

# View last 50 lines
powershell -Command "Get-Content 'C:\ProgramData\FileUploadMonitor\upload_activity.log' -Tail 50"

# Follow logs in real-time
powershell -Command "Get-Content 'C:\ProgramData\FileUploadMonitor\upload_activity.log' -Wait"
```

### Service Management

#### Service Commands

```bash
# Check status
ServiceInstaller.exe status

# Start service
ServiceInstaller.exe start

# Stop service
ServiceInstaller.exe stop

# Restart service
ServiceInstaller.exe stop
ServiceInstaller.exe start

# Uninstall service
ServiceInstaller.exe uninstall
```

#### Using Windows Services Manager

```bash
# Open Services Manager
services.msc

# Search for "File Upload Monitor Service"
# Right-click for options:
#   - Start
#   - Stop
#   - Restart
#   - Properties
```

#### Using PowerShell

```powershell
# Get service status
Get-Service FileUploadMonitorService

# Start service
Start-Service FileUploadMonitorService

# Stop service
Stop-Service FileUploadMonitorService

# Restart service
Restart-Service FileUploadMonitorService

# Remove service
Remove-Service FileUploadMonitorService
```

## Understanding the Output

### Log Entry Structure

Each upload event is logged with:

1. **Timestamp:** `2025-12-09 16:43:10` (YYYY-MM-DD HH:MM:SS)
2. **Log Level:** `[UPLOAD]`, `[INFO]`, `[WARNING]`, `[ERROR]`
3. **Process Information:** Application name and PID
4. **Network Information:** Destination IP and port
5. **File Information:** Filename and full path
6. **Transfer Size:** Data transferred in human-readable format

### Example Log Output

```
[2025-12-09 16:43:10] [INFO] Monitor started
[2025-12-09 16:43:12] [UPLOAD] Process: chrome.exe (PID: 5432)
[2025-12-09 16:43:12] [UPLOAD] Remote: 142.251.41.14:443
[2025-12-09 16:43:12] [UPLOAD] File: report.pdf
[2025-12-09 16:43:12] [UPLOAD] Path: C:\Users\Admin\Documents\report.pdf
[2025-12-09 16:43:12] [UPLOAD] Size: 5.25 MB

[2025-12-09 16:43:15] [UPLOAD] Process: outlook.exe (PID: 3821)
[2025-12-09 16:43:15] [UPLOAD] Remote: 13.107.42.14:587
[2025-12-09 16:43:15] [UPLOAD] File: attachment.xlsx
[2025-12-09 16:43:15] [UPLOAD] Path: C:\Users\Admin\Downloads\attachment.xlsx
[2025-12-09 16:43:15] [UPLOAD] Size: 2.10 MB
```

## Common Use Cases

### Use Case 1: Monitor Sensitive Department

**Scenario:** Monitor file uploads from the Finance department

```bash
# Run Q2 application on Finance workstations
upload_monitor_q2.exe

# Collect logs periodically
# Share with security team for analysis
```

### Use Case 2: Continuous Enterprise Monitoring

**Scenario:** Deploy service across all workstations

```bash
# Install service on each machine
ServiceInstaller.exe install "C:\Program Files\FileUploadMonitor\FileUploadMonitorService.exe"
ServiceInstaller.exe start

# Centralize logs using Group Policy or SIEM
# Aggregate logs from C:\ProgramData\FileUploadMonitor\upload_activity.log
```

### Use Case 3: Incident Response

**Scenario:** Investigate suspected data exfiltration

```bash
# Run Q2 monitoring
upload_monitor_q2.exe

# Wait for suspicious activity
# Export upload_monitor_detailed.log for forensics

# Filter by IP for command & control analysis
# Filter by process for application-level investigation
```

### Use Case 4: Compliance Auditing

**Scenario:** Demonstrate security monitoring for compliance

```bash
# Service running continuously
# Review logs for:
#   - Unauthorized cloud uploads
#   - External IP connections
#   - Sensitive file transfers

# Generate reports from log files
```

## Filtering and Analysis

### Search for Specific Process

```bash
# Using findstr (Windows)
findstr "chrome.exe" upload_monitor_detailed.log

# Using PowerShell
Select-String "chrome.exe" upload_monitor_detailed.log
```

### Search for Specific IP

```bash
# Find connections to specific IP
findstr "142.251.41.14" upload_monitor_detailed.log

# Find all unique IPs
powershell -Command "Select-String 'Remote:' upload_monitor_detailed.log | Select-Object -Unique"
```

### Find Large Transfers

```bash
# Find transfers > 10 MB
powershell -Command "Select-String 'MB|GB' upload_monitor_detailed.log"
```

### Get Statistics

```powershell
# Count uploads by process
(Select-String "Process:" upload_monitor_detailed.log).Line | 
    ForEach-Object {($_ -split ': ')[1]} | 
    Sort-Object | 
    Group-Object

# Count uploads by time period
(Select-String "\[2025-12-09" upload_monitor_detailed.log).Count
```

## Performance Considerations

### CPU Impact
- Typically < 2% CPU usage
- Spikes during heavy network activity
- Adjust `MONITOR_INTERVAL` if needed

### Memory Usage
- ~20 MB baseline for console application
- ~15-25 MB for service
- Increase if monitoring many processes

### Disk Usage
- ~1-2 MB per 1000 upload events
- Implement log rotation for long-term monitoring
- Archive old logs regularly

### Network Monitoring Overhead
- Minimal (< 1% network bandwidth)
- No packet capture, only process tracking

## Best Practices

### Regular Log Rotation

```powershell
# Create backup of log file
Copy-Item "upload_monitor_detailed.log" "upload_monitor_detailed_$(Get-Date -Format 'yyyy-MM-dd_HH-mm-ss').log"

# Clear current log
Clear-Content "upload_monitor_detailed.log"
```

### Regular Service Maintenance

```bash
# Monthly: Restart service to ensure clean state
ServiceInstaller.exe stop
ServiceInstaller.exe start

# Archive logs before restart
# Review logs for anomalies
```

### Security Audit Trail

```bash
# Enable Windows audit logging for the service
# Monitor service start/stop events
# Track log file access
```

### Data Protection

```bash
# Encrypt log files
cipher /e /s:"C:\ProgramData\FileUploadMonitor"

# Set restrictive permissions
icacls "C:\ProgramData\FileUploadMonitor" /inheritance:r /grant:r SYSTEM:(F) /grant:r Administrators:(F)

# Consider archiving to secure server
```

## Troubleshooting Usage Issues

### No Output in Console

**Problem:** Console window shows nothing

**Solutions:**
1. Verify administrator rights
2. Check firewall isn't blocking monitoring
3. Ensure network activity exists
4. Check verbose/debug logging

### Logs Growing Too Fast

**Problem:** Log files becoming too large

**Solutions:**
1. Increase `MONITOR_INTERVAL` in code
2. Implement log rotation
3. Filter specific processes only
4. Archive old logs

### Missing File Information

**Problem:** File names/paths appear as "UNKNOWN"

**Solutions:**
1. Ensure sufficient permissions
2. Check file still exists at monitoring time
3. Verify file path length < MAX_PATH
4. Restart service/console app

### Service Not Logging Events

**Problem:** Service running but no log entries

**Solutions:**
1. Verify service is actually running
2. Check log file permissions
3. Ensure `C:\ProgramData\FileUploadMonitor\` exists
4. Check for error entries in Windows Event Viewer

## Support and Resources

- [INSTALLATION.md](INSTALLATION.md) - Installation troubleshooting
- [README.md](../README.md) - Project overview
- [GitHub Issues](https://github.com/yourusername/FileUploadMonitor/issues)

---

Last Updated: 2025-12-09
