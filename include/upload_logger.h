#ifndef UPLOAD_LOGGER_H
#define UPLOAD_LOGGER_H

#include <stdio.h>
#include <time.h>
#include <windows.h>

#define MAX_LOG_PATH 260
#define MAX_LOG_BUFFER 8192
#define LOG_VERSION "1.0"

// Log level definitions
typedef enum {
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARNING,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_UPLOAD_EVENT
} LogLevel;

// Upload event logging structure
typedef struct {
    time_t timestamp;
    DWORD processId;
    char processName[256];
    char remoteIp[256];
    unsigned short remotePort;
    __int64 bytesTransferred;
    char fileName[MAX_PATH];
    char filePath[MAX_PATH];
} LoggedUploadEvent;

// Logger handle
typedef struct {
    FILE* fileHandle;
    char filePath[MAX_LOG_PATH];
    HANDLE hMutex;
    unsigned long totalEvents;
    unsigned long totalBytesLogged;
} LoggerHandle;

// Function prototypes
LoggerHandle* LoggerInit(const char* logFilePath);
void LoggerClose(LoggerHandle* logger);
void LoggerWrite(LoggerHandle* logger, LogLevel level, const char* format, ...);
void LoggerWriteEvent(LoggerHandle* logger, const LoggedUploadEvent* event);
void LoggerFlush(LoggerHandle* logger);
char* LoggerGetTimeString(time_t timestamp);
void LoggerPrintStats(LoggerHandle* logger);

#endif // UPLOAD_LOGGER_H
