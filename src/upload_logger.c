#include "upload_logger.h"
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

#pragma warning(disable: 4996)

// Initialize logger
LoggerHandle* LoggerInit(const char* logFilePath) {
    LoggerHandle* logger = (LoggerHandle*)malloc(sizeof(LoggerHandle));
    if (!logger) {
        fprintf(stderr, "ERROR: Unable to allocate logger handle\n");
        return NULL;
    }

    strcpy_s(logger->filePath, sizeof(logger->filePath), logFilePath);
    logger->fileHandle = fopen(logFilePath, "a");
    
    if (!logger->fileHandle) {
        fprintf(stderr, "ERROR: Unable to open log file: %s\n", logFilePath);
        free(logger);
        return NULL;
    }

    logger->hMutex = CreateMutexA(NULL, FALSE, NULL);
    logger->totalEvents = 0;
    logger->totalBytesLogged = 0;

    // Write header
    LoggerWrite(logger, LOG_LEVEL_INFO, "========================================");
    LoggerWrite(logger, LOG_LEVEL_INFO, "Upload Monitor Log - Version %s", LOG_VERSION);
    LoggerWrite(logger, LOG_LEVEL_INFO, "Started: %s", LoggerGetTimeString(time(NULL)));
    LoggerWrite(logger, LOG_LEVEL_INFO, "========================================");

    return logger;
}

// Close logger
void LoggerClose(LoggerHandle* logger) {
    if (!logger) return;

    LoggerWrite(logger, LOG_LEVEL_INFO, "========================================");
    LoggerWrite(logger, LOG_LEVEL_INFO, "Monitor stopped at: %s", LoggerGetTimeString(time(NULL)));
    LoggerPrintStats(logger);
    LoggerWrite(logger, LOG_LEVEL_INFO, "========================================");
    LoggerFlush(logger);

    if (logger->fileHandle) {
        fclose(logger->fileHandle);
    }
    if (logger->hMutex) {
        CloseHandle(logger->hMutex);
    }
    free(logger);
}

// Get time string
char* LoggerGetTimeString(time_t timestamp) {
    static char buffer[32];
    struct tm* timeinfo = localtime(&timestamp);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeinfo);
    return buffer;
}

// Write log entry
void LoggerWrite(LoggerHandle* logger, LogLevel level, const char* format, ...) {
    if (!logger || !logger->fileHandle) return;

    va_list args;
    char buffer[MAX_LOG_BUFFER];
    const char* levelStr = "";
    time_t now = time(NULL);
    char timestamp[32];

    // Get level string
    switch (level) {
        case LOG_LEVEL_INFO:
            levelStr = "INFO";
            break;
        case LOG_LEVEL_WARNING:
            levelStr = "WARNING";
            break;
        case LOG_LEVEL_ERROR:
            levelStr = "ERROR";
            break;
        case LOG_LEVEL_UPLOAD_EVENT:
            levelStr = "UPLOAD";
            break;
        default:
            levelStr = "UNKNOWN";
    }

    strcpy_s(timestamp, sizeof(timestamp), LoggerGetTimeString(now));

    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    // Write to console
    printf("[%s] [%s] %s\n", timestamp, levelStr, buffer);
    fflush(stdout);

    // Write to file
    WaitForSingleObject(logger->hMutex, INFINITE);
    fprintf(logger->fileHandle, "[%s] [%s] %s\n", timestamp, levelStr, buffer);
    fflush(logger->fileHandle);
    ReleaseMutex(logger->hMutex);
}

// Write upload event to log
void LoggerWriteEvent(LoggerHandle* logger, const LoggedUploadEvent* event) {
    if (!logger || !event) return;

    char dataSize[32];
    __int64 bytes = event->bytesTransferred;

    // Format data size
    if (bytes >= 1024 * 1024 * 1024) {
        snprintf(dataSize, sizeof(dataSize), "%.2f GB", (double)bytes / (1024 * 1024 * 1024));
    } else if (bytes >= 1024 * 1024) {
        snprintf(dataSize, sizeof(dataSize), "%.2f MB", (double)bytes / (1024 * 1024));
    } else if (bytes >= 1024) {
        snprintf(dataSize, sizeof(dataSize), "%.2f KB", (double)bytes / 1024);
    } else {
        snprintf(dataSize, sizeof(dataSize), "%lld B", bytes);
    }

    LoggerWrite(logger, LOG_LEVEL_UPLOAD_EVENT, "===== UPLOAD DETECTED =====");
    LoggerWrite(logger, LOG_LEVEL_UPLOAD_EVENT, "Date/Time: %s", LoggerGetTimeString(event->timestamp));
    LoggerWrite(logger, LOG_LEVEL_UPLOAD_EVENT, "Remote IP: %s:%u", event->remoteIp, event->remotePort);
    LoggerWrite(logger, LOG_LEVEL_UPLOAD_EVENT, "Process: %s (PID: %lu)", event->processName, event->processId);
    LoggerWrite(logger, LOG_LEVEL_UPLOAD_EVENT, "File Name: %s", event->fileName);
    LoggerWrite(logger, LOG_LEVEL_UPLOAD_EVENT, "File Path: %s", event->filePath);
    LoggerWrite(logger, LOG_LEVEL_UPLOAD_EVENT, "Data Transferred: %s (%lld bytes)", dataSize, bytes);
    LoggerWrite(logger, LOG_LEVEL_UPLOAD_EVENT, "===========================");

    logger->totalEvents++;
    logger->totalBytesLogged += bytes;
}

// Flush logger
void LoggerFlush(LoggerHandle* logger) {
    if (!logger || !logger->fileHandle) return;

    WaitForSingleObject(logger->hMutex, INFINITE);
    fflush(logger->fileHandle);
    ReleaseMutex(logger->hMutex);
}

// Print statistics
void LoggerPrintStats(LoggerHandle* logger) {
    if (!logger) return;

    char totalSizeStr[32];
    __int64 bytes = logger->totalBytesLogged;

    if (bytes >= 1024 * 1024 * 1024) {
        snprintf(totalSizeStr, sizeof(totalSizeStr), "%.2f GB", (double)bytes / (1024 * 1024 * 1024));
    } else if (bytes >= 1024 * 1024) {
        snprintf(totalSizeStr, sizeof(totalSizeStr), "%.2f MB", (double)bytes / (1024 * 1024));
    } else if (bytes >= 1024) {
        snprintf(totalSizeStr, sizeof(totalSizeStr), "%.2f KB", (double)bytes / 1024);
    } else {
        snprintf(totalSizeStr, sizeof(totalSizeStr), "%lld B", bytes);
    }

    LoggerWrite(logger, LOG_LEVEL_INFO, "Total Upload Events Logged: %lu", logger->totalEvents);
    LoggerWrite(logger, LOG_LEVEL_INFO, "Total Data Transferred: %s", totalSizeStr);
}
