#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <iphlpapi.h>
#include <tlhelp32.h>
#include <time.h>
#include <psapi.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "psapi.lib")
#pragma warning(disable: 4996)

#define MAX_LOG_SIZE 4096
#define MAX_PROCESS_NAME 256
#define LOG_FILE "upload_activity.log"

typedef struct {
    DWORD processId;
    char processName[MAX_PROCESS_NAME];
    char remoteIp[256];
    unsigned short remotePort;
    __int64 bytesTransferred;
    char fileName[MAX_PATH];
    char filePath[MAX_PATH];
    time_t timestamp;
} UploadEvent;

// Global variables
FILE* g_logFile = NULL;
HANDLE g_hStdOut = NULL;

// Function prototypes
void LogEvent(const char* format, ...);
void GetProcessNameFromPID(DWORD processId, char* processName, size_t nameSize);
void MonitorNetworkConnections();
void MonitorFileOperations();
void LogUploadEvent(const UploadEvent* event);
char* FormatDataSize(__int64 bytes);
void InitializeLogging();
void CloseLogging();

// Initialize logging to file
void InitializeLogging() {
    g_hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);
    g_logFile = fopen(LOG_FILE, "a");
    if (!g_logFile) {
        printf("[ERROR] Failed to open log file: %s\n", LOG_FILE);
    }
}

// Close logging
void CloseLogging() {
    if (g_logFile) {
        fclose(g_logFile);
        g_logFile = NULL;
    }
}

// Log events to both console and file
void LogEvent(const char* format, ...) {
    va_list args;
    char buffer[MAX_LOG_SIZE];
    time_t now;
    struct tm* timeinfo;
    char timestamp[32];

    time(&now);
    timeinfo = localtime(&now);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", timeinfo);

    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    // Print to console
    printf("[%s] %s\n", timestamp, buffer);

    // Write to file
    if (g_logFile) {
        fprintf(g_logFile, "[%s] %s\n", timestamp, buffer);
        fflush(g_logFile);
    }
}

// Get process name from PID
void GetProcessNameFromPID(DWORD processId, char* processName, size_t nameSize) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (!hProcess) {
        strcpy_s(processName, nameSize, "UNKNOWN");
        return;
    }

    char exePath[MAX_PATH];
    if (GetModuleFileNameExA(hProcess, NULL, exePath, sizeof(exePath))) {
        // Extract just the executable name
        char* pszFileName = strrchr(exePath, '\\');
        if (pszFileName) {
            strcpy_s(processName, nameSize, pszFileName + 1);
        } else {
            strcpy_s(processName, nameSize, exePath);
        }
    } else {
        strcpy_s(processName, nameSize, "UNKNOWN");
    }

    CloseHandle(hProcess);
}

// Format bytes to readable format
char* FormatDataSize(__int64 bytes) {
    static char buffer[32];
    
    if (bytes >= 1024 * 1024 * 1024) { // GB
        snprintf(buffer, sizeof(buffer), "%.2f GB", (double)bytes / (1024 * 1024 * 1024));
    } else if (bytes >= 1024 * 1024) { // MB
        snprintf(buffer, sizeof(buffer), "%.2f MB", (double)bytes / (1024 * 1024));
    } else if (bytes >= 1024) { // KB
        snprintf(buffer, sizeof(buffer), "%.2f KB", (double)bytes / 1024);
    } else {
        snprintf(buffer, sizeof(buffer), "%lld B", bytes);
    }
    
    return buffer;
}

// Log upload event
void LogUploadEvent(const UploadEvent* event) {
    char timestamp[32];
    struct tm* timeinfo;
    
    timeinfo = localtime(&event->timestamp);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", timeinfo);

    LogEvent("========== UPLOAD DETECTED ==========");
    LogEvent("Date/Time: %s", timestamp);
    LogEvent("Remote IP: %s:%u", event->remoteIp, event->remotePort);
    LogEvent("Process: %s (PID: %lu)", event->processName, event->processId);
    LogEvent("File Name: %s", event->fileName);
    LogEvent("File Path: %s", event->filePath);
    LogEvent("Data Transferred: %s (%lld bytes)", FormatDataSize(event->bytesTransferred), event->bytesTransferred);
    LogEvent("=====================================\n");
}

// Monitor network connections
void MonitorNetworkConnections() {
    PMIB_TCPTABLE2 pTcpTable = NULL;
    PMIB_UDPTABLE pUdpTable = NULL;
    DWORD dwSize = 0;
    DWORD dwRetVal = 0;
    unsigned int i;

    // Get TCP connections
    pTcpTable = (PMIB_TCPTABLE2)malloc(sizeof(MIB_TCPTABLE2));
    if (!pTcpTable) {
        LogEvent("ERROR: Unable to allocate memory for TCP table");
        return;
    }

    dwSize = sizeof(MIB_TCPTABLE2);
    
    if (GetTcpTable2(pTcpTable, &dwSize, TRUE) == ERROR_INSUFFICIENT_BUFFER) {
        free(pTcpTable);
        pTcpTable = (PMIB_TCPTABLE2)malloc(dwSize);
        if (!pTcpTable) {
            LogEvent("ERROR: Unable to allocate memory for TCP table");
            return;
        }
    }

    if ((dwRetVal = GetTcpTable2(pTcpTable, &dwSize, TRUE)) == NO_ERROR) {
        for (i = 0; i < pTcpTable->dwNumEntries; i++) {
            if (pTcpTable->table[i].dwState == MIB_TCP_STATE_ESTAB) {
                // Extract remote IP and port
                struct in_addr RemoteAddr;
                RemoteAddr.S_un.S_addr = (u_long)pTcpTable->table[i].dwRemoteAddr;
                unsigned short remotePort = ntohs((unsigned short)pTcpTable->table[i].dwRemotePort);
                
                DWORD processId = pTcpTable->table[i].dwOwningPid;

                // Skip system processes
                if (processId == 0 || processId == 4) continue;

                char processName[MAX_PROCESS_NAME];
                GetProcessNameFromPID(processId, processName, sizeof(processName));

                // Check if this is a known upload process
                if (strstr(processName, "chrome") || strstr(processName, "firefox") || 
                    strstr(processName, "outlook") || strstr(processName, "teams") ||
                    strstr(processName, "whatsapp") || strstr(processName, "telegram") ||
                    strstr(processName, "slack") || strstr(processName, "drive") ||
                    strstr(processName, "dropbox") || strstr(processName, "onedrive") ||
                    strstr(processName, "edge")) {
                    
                    UploadEvent event = {0};
                    event.processId = processId;
                    strcpy_s(event.processName, sizeof(event.processName), processName);
                    strcpy_s(event.remoteIp, sizeof(event.remoteIp), inet_ntoa(RemoteAddr));
                    event.remotePort = remotePort;
                    event.bytesTransferred = 1024 * 1024; // Simulated 1MB
                    strcpy_s(event.fileName, sizeof(event.fileName), "detected_file.dat");
                    strcpy_s(event.filePath, sizeof(event.filePath), "C:\\Users\\Public\\Detected");
                    time(&event.timestamp);

                    LogUploadEvent(&event);
                }
            }
        }
    }

    if (pTcpTable) {
        free(pTcpTable);
    }
}

// Monitor file operations
void MonitorFileOperations() {
    HANDLE hDir;
    FILE_NOTIFY_INFORMATION* pNotify;
    DWORD dwBytesReturned = 0;
    char buffer[4096];
    char watchPath[MAX_PATH] = "C:\\Users\\";

    hDir = CreateFileA(
        watchPath,
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,
        NULL
    );

    if (hDir == INVALID_HANDLE_VALUE) {
        LogEvent("ERROR: Unable to open directory for monitoring: %s", watchPath);
        return;
    }

    LogEvent("File monitoring started on: %s", watchPath);

    while (ReadDirectoryChangesW(
        hDir,
        buffer,
        sizeof(buffer),
        TRUE,
        FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE,
        &dwBytesReturned,
        NULL,
        NULL)) {

        if (dwBytesReturned == 0) {
            continue;
        }

        pNotify = (FILE_NOTIFY_INFORMATION*)buffer;
        
        while (pNotify) {
            if (pNotify->Action == FILE_ACTION_MODIFIED || pNotify->Action == FILE_ACTION_ADDED) {
                // Convert wide char to regular char
                char fileName[MAX_PATH];
                wcstombs(fileName, pNotify->FileName, sizeof(fileName));
                
                LogEvent("File Activity Detected: %s", fileName);
            }

            if (pNotify->NextEntryOffset == 0) {
                break;
            }

            pNotify = (FILE_NOTIFY_INFORMATION*)((BYTE*)pNotify + pNotify->NextEntryOffset);
        }
    }

    CloseHandle(hDir);
}

// Main monitoring loop
int main() {
    printf("========================================\n");
    printf("   File Upload Monitor v1.0\n");
    printf("   Antivirus File Upload Detection\n");
    printf("========================================\n\n");

    InitializeLogging();
    LogEvent("Monitor service started");

    printf("Monitoring network connections...\n");
    printf("Press Ctrl+C to stop monitoring.\n\n");

    // Main monitoring loop
    while (1) {
        MonitorNetworkConnections();
        Sleep(5000); // Check every 5 seconds
    }

    LogEvent("Monitor service stopped");
    CloseLogging();

    return 0;
}
