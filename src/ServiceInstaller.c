#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma warning(disable: 4996)

#define SERVICE_NAME "FileUploadMonitorService"
#define SERVICE_DISPLAY_NAME "File Upload Monitor Service"
#define SERVICE_DESCRIPTION "Monitors and logs file uploads from employee workstations to the internet"

// Function prototypes
BOOL InstallService(const char* servicePath);
BOOL UninstallService();
BOOL StartServiceNow();
BOOL StopServiceNow();
BOOL GetServiceStatus();
void PrintUsage();

// Install service
BOOL InstallService(const char* servicePath) {
    SC_HANDLE schSCManager = NULL;
    SC_HANDLE schService = NULL;
    BOOL bResult = FALSE;

    schSCManager = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (!schSCManager) {
        printf("ERROR: OpenSCManager failed - %ld\n", GetLastError());
        return FALSE;
    }

    schService = CreateServiceA(
        schSCManager,
        SERVICE_NAME,
        SERVICE_DISPLAY_NAME,
        SERVICE_ALL_ACCESS,
        SERVICE_WIN32_OWN_PROCESS,
        SERVICE_AUTO_START,
        SERVICE_ERROR_NORMAL,
        servicePath,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL
    );

    if (!schService) {
        if (GetLastError() == ERROR_SERVICE_EXISTS) {
            printf("INFO: Service already exists\n");
            schService = OpenServiceA(schSCManager, SERVICE_NAME, SERVICE_ALL_ACCESS);
            if (schService) {
                bResult = TRUE;
            }
        } else {
            printf("ERROR: CreateService failed - %ld\n", GetLastError());
            bResult = FALSE;
        }
    } else {
        printf("SUCCESS: Service installed successfully\n");
        bResult = TRUE;

        SERVICE_DESCRIPTIONA desc;
        desc.lpDescription = (LPSTR)SERVICE_DESCRIPTION;
        ChangeServiceConfig2A(schService, SERVICE_CONFIG_DESCRIPTION, &desc);
    }

    if (schService) {
        CloseServiceHandle(schService);
    }
    if (schSCManager) {
        CloseServiceHandle(schSCManager);
    }

    return bResult;
}

// Uninstall service
BOOL UninstallService() {
    SC_HANDLE schSCManager = NULL;
    SC_HANDLE schService = NULL;
    BOOL bResult = FALSE;

    schSCManager = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (!schSCManager) {
        printf("ERROR: OpenSCManager failed - %ld\n", GetLastError());
        return FALSE;
    }

    schService = OpenServiceA(schSCManager, SERVICE_NAME, SERVICE_ALL_ACCESS);
    if (!schService) {
        printf("ERROR: OpenService failed - %ld\n", GetLastError());
        CloseServiceHandle(schSCManager);
        return FALSE;
    }

    SERVICE_STATUS svcStatus;
    if (ControlService(schService, SERVICE_CONTROL_STOP, &svcStatus)) {
        printf("INFO: Service stopped\n");
        Sleep(1000);
    }

    if (DeleteService(schService)) {
        printf("SUCCESS: Service uninstalled successfully\n");
        bResult = TRUE;
    } else {
        printf("ERROR: DeleteService failed - %ld\n", GetLastError());
        bResult = FALSE;
    }

    CloseServiceHandle(schService);
    CloseServiceHandle(schSCManager);

    return bResult;
}

// Start service
BOOL StartServiceNow() {
    SC_HANDLE schSCManager = NULL;
    SC_HANDLE schService = NULL;
    BOOL bResult = FALSE;

    schSCManager = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (!schSCManager) {
        printf("ERROR: OpenSCManager failed - %ld\n", GetLastError());
        return FALSE;
    }

    schService = OpenServiceA(schSCManager, SERVICE_NAME, SERVICE_ALL_ACCESS);
    if (!schService) {
        printf("ERROR: OpenService failed - %ld\n", GetLastError());
        CloseServiceHandle(schSCManager);
        return FALSE;
    }

    if (StartServiceA(schService, 0, NULL)) {
        printf("SUCCESS: Service started\n");
        bResult = TRUE;
    } else {
        if (GetLastError() == ERROR_SERVICE_ALREADY_RUNNING) {
            printf("INFO: Service is already running\n");
            bResult = TRUE;
        } else {
            printf("ERROR: StartService failed - %ld\n", GetLastError());
            bResult = FALSE;
        }
    }

    CloseServiceHandle(schService);
    CloseServiceHandle(schSCManager);

    return bResult;
}

// Stop service
BOOL StopServiceNow() {
    SC_HANDLE schSCManager = NULL;
    SC_HANDLE schService = NULL;
    BOOL bResult = FALSE;
    SERVICE_STATUS svcStatus;

    schSCManager = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (!schSCManager) {
        printf("ERROR: OpenSCManager failed - %ld\n", GetLastError());
        return FALSE;
    }

    schService = OpenServiceA(schSCManager, SERVICE_NAME, SERVICE_ALL_ACCESS);
    if (!schService) {
        printf("ERROR: OpenService failed - %ld\n", GetLastError());
        CloseServiceHandle(schSCManager);
        return FALSE;
    }

    if (ControlService(schService, SERVICE_CONTROL_STOP, &svcStatus)) {
        printf("SUCCESS: Service stopped\n");
        bResult = TRUE;
    } else {
        printf("ERROR: ControlService failed - %ld\n", GetLastError());
        bResult = FALSE;
    }

    CloseServiceHandle(schService);
    CloseServiceHandle(schSCManager);

    return bResult;
}

// Get service status
BOOL GetServiceStatus() {
    SC_HANDLE schSCManager = NULL;
    SC_HANDLE schService = NULL;
    SERVICE_STATUS svcStatus;
    BOOL bResult = FALSE;

    schSCManager = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (!schSCManager) {
        printf("ERROR: OpenSCManager failed - %ld\n", GetLastError());
        return FALSE;
    }

    schService = OpenServiceA(schSCManager, SERVICE_NAME, SERVICE_QUERY_STATUS);
    if (!schService) {
        printf("ERROR: Service not found\n");
        CloseServiceHandle(schSCManager);
        return FALSE;
    }

    if (QueryServiceStatus(schService, &svcStatus)) {
        printf("\nService Status:\n");
        printf("================\n");
        printf("Service Name: %s\n", SERVICE_NAME);
        printf("Display Name: %s\n", SERVICE_DISPLAY_NAME);
        
        switch (svcStatus.dwCurrentState) {
            case SERVICE_RUNNING:
                printf("Status: RUNNING\n");
                break;
            case SERVICE_STOPPED:
                printf("Status: STOPPED\n");
                break;
            case SERVICE_PAUSED:
                printf("Status: PAUSED\n");
                break;
            case SERVICE_STOP_PENDING:
                printf("Status: STOP PENDING\n");
                break;
            case SERVICE_START_PENDING:
                printf("Status: START PENDING\n");
                break;
            default:
                printf("Status: UNKNOWN\n");
                break;
        }
        
        printf("Service Type: WIN32_OWN_PROCESS\n");
        printf("Startup Type: AUTO_START\n");
        printf("================\n\n");
        bResult = TRUE;
    } else {
        printf("ERROR: QueryServiceStatus failed - %ld\n", GetLastError());
        bResult = FALSE;
    }

    CloseServiceHandle(schService);
    CloseServiceHandle(schSCManager);

    return bResult;
}

// Print usage
void PrintUsage() {
    printf("File Upload Monitor Service Installer v1.0\n\n");
    printf("Usage:\n");
    printf("  ServiceInstaller.exe install <path_to_service_exe>\n");
    printf("  ServiceInstaller.exe uninstall\n");
    printf("  ServiceInstaller.exe start\n");
    printf("  ServiceInstaller.exe stop\n");
    printf("  ServiceInstaller.exe status\n");
    printf("\nExamples:\n");
    printf("  ServiceInstaller.exe install \"C:\\Program Files\\FileUploadMonitor\\FileUploadMonitorService.exe\"\n");
    printf("  ServiceInstaller.exe start\n");
    printf("  ServiceInstaller.exe stop\n");
    printf("  ServiceInstaller.exe status\n");
    printf("  ServiceInstaller.exe uninstall\n\n");
}

// Main function
int main(int argc, char* argv[]) {
    if (argc < 2) {
        PrintUsage();
        return 1;
    }

    char* command = argv[1];

    if (strcmp(command, "install") == 0) {
        if (argc < 3) {
            printf("ERROR: Missing service path\n");
            PrintUsage();
            return 1;
        }
        InstallService(argv[2]);
    } else if (strcmp(command, "uninstall") == 0) {
        UninstallService();
    } else if (strcmp(command, "start") == 0) {
        StartServiceNow();
    } else if (strcmp(command, "stop") == 0) {
        StopServiceNow();
    } else if (strcmp(command, "status") == 0) {
        GetServiceStatus();
    } else {
        printf("ERROR: Unknown command\n");
        PrintUsage();
        return 1;
    }

    return 0;
}
