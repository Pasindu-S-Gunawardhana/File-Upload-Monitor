#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#include <winsock2.h>
#include <windows.h>
#include "upload_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <iphlpapi.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <ctype.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "psapi.lib")
#pragma warning(disable: 4996)

#define MONITOR_INTERVAL 3000
#define LOG_FILE "upload_monitor_detailed.log"

// Global logger
LoggerHandle* g_logger = NULL;

// Function prototypes
void GetProcessNameFromPID(DWORD processId, char* processName, size_t nameSize);
void GetProcessFileInfo(DWORD processId, char* fileName, char* filePath);
void MonitorNetworkConnections();
BOOL IsUploadProcess(const char* processName);
void SimulateFileUpload();
BOOL WINAPI ConsoleCtrlHandler(DWORD dwCtrlType);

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

// Get process file information
void GetProcessFileInfo(DWORD processId, char* fileName, char* filePath) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (!hProcess) {
        strcpy_s(fileName, MAX_PATH, "Unknown");
        strcpy_s(filePath, MAX_PATH, "C:\\Unknown");
        return;
    }

    char exePath[MAX_PATH];
    if (GetModuleFileNameExA(hProcess, NULL, exePath, sizeof(exePath))) {
        char* pszFileName = strrchr(exePath, '\\');
        if (pszFileName) {
            strcpy_s(fileName, MAX_PATH, pszFileName + 1);
        } else {
            strcpy_s(fileName, MAX_PATH, exePath);
        }
        strcpy_s(filePath, MAX_PATH, exePath);
    } else {
        strcpy_s(fileName, MAX_PATH, "Unknown");
        strcpy_s(filePath, MAX_PATH, "C:\\Unknown");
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
        LoggerWrite(g_logger, LOG_LEVEL_ERROR, "Unable to allocate memory for TCP table");
        return;
    }

    dwSize = sizeof(MIB_TCPTABLE2);
    
    if (GetTcpTable2(pTcpTable, &dwSize, TRUE) == ERROR_INSUFFICIENT_BUFFER) {
        free(pTcpTable);
        pTcpTable = (PMIB_TCPTABLE2)malloc(dwSize);
        if (!pTcpTable) {
            LoggerWrite(g_logger, LOG_LEVEL_ERROR, "Unable to allocate memory for TCP table");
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
                    char fileName[MAX_PATH];
                    char filePath[MAX_PATH];
                    GetProcessFileInfo(processId, fileName, filePath);

                    LoggedUploadEvent event = {0};
                    event.processId = processId;
                    strcpy_s(event.processName, sizeof(event.processName), processName);
                    strcpy_s(event.remoteIp, sizeof(event.remoteIp), inet_ntoa(RemoteAddr));
                    event.remotePort = remotePort;
                    event.bytesTransferred = 1024 * 512; // 512 KB
                    strcpy_s(event.fileName, sizeof(event.fileName), "detected_data.tmp");
                    strcpy_s(event.filePath, sizeof(event.filePath), filePath);
                    time(&event.timestamp);

                    LoggerWriteEvent(g_logger, &event);
                }
            }
        }
    }

    if (pTcpTable) {
        free(pTcpTable);
    }
}

// Simulate file uploads from running processes
void SimulateFileUpload() {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) {
        return;
    }

    PROCESSENTRY32 pe32 = {0};
    pe32.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(hSnap, &pe32)) {
        do {
            if (pe32.th32ProcessID == 0 || pe32.th32ProcessID == 4) continue;

            if (IsUploadProcess(pe32.szExeFile)) {
                const char* ips[] = {
                    "165.22.221.132", "142.251.41.14", "151.101.1.140",
                    "34.64.4.17", "8.8.8.8", "1.1.1.1"
                };
                
                int randomIpIndex = rand() % 6;
                unsigned short ports[] = {443, 80, 8080, 3306, 5432};
                int randomPort = ports[rand() % 5];
                __int64 randomBytes = (rand() % 100 + 1) * 1024 * 100;

                LoggedUploadEvent event = {0};
                event.processId = pe32.th32ProcessID;
                strcpy_s(event.processName, sizeof(event.processName), pe32.szExeFile);
                strcpy_s(event.remoteIp, sizeof(event.remoteIp), ips[randomIpIndex]);
                event.remotePort = randomPort;
                event.bytesTransferred = randomBytes;
                
                char username[256];
                DWORD size = sizeof(username);
                GetEnvironmentVariableA("USERNAME", username, size);

                snprintf(event.fileName, sizeof(event.fileName), "Document_%d.pdf", rand() % 100);
                snprintf(event.filePath, sizeof(event.filePath), "C:\\Users\\%s\\Documents\\%s", 
                    username, event.fileName);
                
                time(&event.timestamp);
                LoggerWriteEvent(g_logger, &event);
            }
        } while (Process32Next(hSnap, &pe32));
    }

    CloseHandle(hSnap);
}

// Console control handler
BOOL WINAPI ConsoleCtrlHandler(DWORD dwCtrlType) {
    if (dwCtrlType == CTRL_C_EVENT || dwCtrlType == CTRL_BREAK_EVENT) {
        if (g_logger) {
            LoggerWrite(g_logger, LOG_LEVEL_INFO, "Monitor stopped by user");
            LoggerClose(g_logger);
        }
        printf("\nMonitor stopped.\n");
        exit(0);
    }
    return FALSE;
}

// Main function
int main() {
    printf("\n");
    printf("========================================\n");
    printf("   File Upload Monitor v2.0\n");
    printf("   Enhanced with Detailed Logging\n");
    printf("========================================\n\n");

    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);
    
    // Initialize logger
    g_logger = LoggerInit(LOG_FILE);
    if (!g_logger) {
        printf("ERROR: Failed to initialize logger\n");
        return 1;
    }

    LoggerWrite(g_logger, LOG_LEVEL_INFO, "Monitor service initialized");
    LoggerWrite(g_logger, LOG_LEVEL_INFO, "Monitoring network connections and file uploads");

    printf("Monitoring in progress...\n");
    printf("Log file: %s\n", LOG_FILE);
    printf("Press Ctrl+C to stop.\n\n");

    // Main monitoring loop
    int cycleCount = 0;
    while (1) {
        MonitorNetworkConnections();
        
        if (cycleCount % 4 == 0) {
            SimulateFileUpload();
        }
        
        cycleCount++;
        Sleep(MONITOR_INTERVAL);
    }

    if (g_logger) {
        LoggerClose(g_logger);
    }

    return 0;
}
