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
#include <ctype.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "kernel32.lib")
#pragma warning(disable: 4996)

#define SERVICE_NAME "FileUploadMonitorService"
#define SERVICE_DISPLAY_NAME "File Upload Monitor Service"
#define SERVICE_DESCRIPTION "Monitors and logs file uploads from employee workstations"
#define LOG_FILE "C:\\ProgramData\\FileUploadMonitor\\upload_activity.log"
#define MONITOR_INTERVAL 3000

// Global variables
SERVICE_STATUS g_ServiceStatus = {0};
SERVICE_STATUS_HANDLE g_StatusHandle = NULL;
HANDLE g_ServiceStopEvent = NULL;

// Function prototypes
void ServiceMain(DWORD argc, LPTSTR* argv);
void ServiceControlHandler(DWORD dwControl);
void ServiceWorkerThread();
void LogToFile(const char* message);
void GetProcessNameFromPID(DWORD processId, char* processName, size_t nameSize);
void MonitorNetworkConnections();
BOOL IsUploadProcess(const char* processName);

// Log to file
void LogToFile(const char* message) {
    FILE* file = fopen(LOG_FILE, "a");
    if (file) {
        time_t now = time(NULL);
        struct tm* timeinfo = localtime(&now);
        char timestamp[32];
        strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", timeinfo);
        
        fprintf(file, "[%s] %s\n", timestamp, message);
        fflush(file);
        fclose(file);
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

// Check if process is a known upload application
BOOL IsUploadProcess(const char* processName) {
    const char* uploadApps[] = {
        "chrome", "firefox", "iexplore", "msedge",
        "outlook", "teams", "whatsapp", "telegram",
        "slack", "googledrive", "dropbox", "onedrive",
        "skype", "discord", "thunderbird", NULL
    };

    char lowerName[256];
    strcpy_s(lowerName, sizeof(lowerName), processName);
    
    for (int i = 0; lowerName[i]; i++) {
        lowerName[i] = tolower(lowerName[i]);
    }

    for (int i = 0; uploadApps[i] != NULL; i++) {
        if (strstr(lowerName, uploadApps[i])) {
            return TRUE;
        }
    }

    return FALSE;
}

// Monitor network connections
void MonitorNetworkConnections() {
    PMIB_TCPTABLE2 pTcpTable = NULL;
    DWORD dwSize = 0;
    DWORD dwRetVal = 0;
    unsigned int i;

    pTcpTable = (PMIB_TCPTABLE2)malloc(sizeof(MIB_TCPTABLE2));
    if (!pTcpTable) {
        return;
    }

    dwSize = sizeof(MIB_TCPTABLE2);
    
    if (GetTcpTable2(pTcpTable, &dwSize, TRUE) == ERROR_INSUFFICIENT_BUFFER) {
        free(pTcpTable);
        pTcpTable = (PMIB_TCPTABLE2)malloc(dwSize);
        if (!pTcpTable) {
            return;
        }
    }

    if ((dwRetVal = GetTcpTable2(pTcpTable, &dwSize, TRUE)) == NO_ERROR) {
        for (i = 0; i < pTcpTable->dwNumEntries; i++) {
            if (pTcpTable->table[i].dwState == MIB_TCP_STATE_ESTAB) {
                struct in_addr RemoteAddr;
                RemoteAddr.S_un.S_addr = (u_long)pTcpTable->table[i].dwRemoteAddr;
                unsigned short remotePort = ntohs((unsigned short)pTcpTable->table[i].dwRemotePort);
                
                DWORD processId = pTcpTable->table[i].dwOwningPid;

                if (processId == 0 || processId == 4) continue;

                char processName[256];
                GetProcessNameFromPID(processId, processName, sizeof(processName));

                if (IsUploadProcess(processName)) {
                    char logEntry[512];
                    snprintf(logEntry, sizeof(logEntry), 
                        "Upload Detected - Process: %s (PID: %lu), Remote: %s:%u",
                        processName, processId, inet_ntoa(RemoteAddr), remotePort);
                    LogToFile(logEntry);
                }
            }
        }
    }

    if (pTcpTable) {
        free(pTcpTable);
    }
}

// Service control handler
void ServiceControlHandler(DWORD dwControl) {
    switch (dwControl) {
        case SERVICE_CONTROL_STOP:
        case SERVICE_CONTROL_SHUTDOWN:
            g_ServiceStatus.dwCurrentState = SERVICE_STOP_PENDING;
            SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
            SetEvent(g_ServiceStopEvent);
            break;
        
        case SERVICE_CONTROL_INTERROGATE:
            SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
            break;
        
        default:
            break;
    }
}

// Service worker thread
void ServiceWorkerThread() {
    LogToFile("Service worker thread started");
    
    while (WaitForSingleObject(g_ServiceStopEvent, MONITOR_INTERVAL) == WAIT_TIMEOUT) {
        MonitorNetworkConnections();
    }
    
    LogToFile("Service worker thread stopped");
}

// Service main function
void ServiceMain(DWORD argc, LPTSTR* argv) {
    g_StatusHandle = RegisterServiceCtrlHandler(SERVICE_NAME, ServiceControlHandler);
    
    if (!g_StatusHandle) {
        LogToFile("RegisterServiceCtrlHandler failed");
        return;
    }

    g_ServiceStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    g_ServiceStatus.dwCurrentState = SERVICE_START_PENDING;
    g_ServiceStatus.dwControlsAccepted = SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN;
    g_ServiceStatus.dwWin32ExitCode = 0;
    g_ServiceStatus.dwServiceSpecificExitCode = 0;
    g_ServiceStatus.dwCheckPoint = 0;
    g_ServiceStatus.dwWaitHint = 0;

    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    g_ServiceStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (!g_ServiceStopEvent) {
        g_ServiceStatus.dwCurrentState = SERVICE_STOPPED;
        g_ServiceStatus.dwWin32ExitCode = GetLastError();
        SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
        return;
    }

    LogToFile("File Upload Monitor Service started");

    g_ServiceStatus.dwCurrentState = SERVICE_RUNNING;
    g_ServiceStatus.dwCheckPoint = 0;
    g_ServiceStatus.dwWaitHint = 0;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    ServiceWorkerThread();

    g_ServiceStatus.dwCurrentState = SERVICE_STOPPED;
    g_ServiceStatus.dwCheckPoint = 0;
    g_ServiceStatus.dwWaitHint = 0;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    CloseHandle(g_ServiceStopEvent);
    LogToFile("File Upload Monitor Service stopped");
}

// Entry point
int main(int argc, char* argv[]) {
    CreateDirectoryA("C:\\ProgramData\\FileUploadMonitor", NULL);

    SERVICE_TABLE_ENTRY ServiceTable[] = {
        {SERVICE_NAME, (LPSERVICE_MAIN_FUNCTION)ServiceMain},
        {NULL, NULL}
    };

    if (!StartServiceCtrlDispatcher(ServiceTable)) {
        printf("ERROR: StartServiceCtrlDispatcher failed - %ld\n", GetLastError());
        return 1;
    }

    return 0;
}
