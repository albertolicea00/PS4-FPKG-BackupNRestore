#pragma once

#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <sys/stat.h>

inline FILE* appLogFile = nullptr;
// The operation worker thread logs too.
inline std::mutex appLogMutex;

inline void appLogOpen() {
#ifdef PS4_BUILD
    mkdir("/data/PS4-FPKG-Backup-n-Restore", 0777);
    appLogFile = std::fopen("/data/PS4-FPKG-Backup-n-Restore/app.log", "ab");
#else
    appLogFile = std::fopen("fpkg-manager.log", "ab");
#endif
    if (appLogFile) {
        std::fprintf(appLogFile, "\n--- PS4 FPKG Backup & Restore session ---\n");
        std::fflush(appLogFile);
    }
}

inline void appLogClose() {
    if (!appLogFile) return;
    std::fflush(appLogFile);
    std::fclose(appLogFile);
    appLogFile = nullptr;
}

inline void appLog(const char* format, ...) {
    std::lock_guard<std::mutex> lock(appLogMutex);
    va_list args;
    va_start(args, format);
    std::va_list fileArgs;
    va_copy(fileArgs, args);
    std::vfprintf(stderr, format, args);
    std::fputc('\n', stderr);
    if (appLogFile) {
        std::vfprintf(appLogFile, format, fileArgs);
        std::fputc('\n', appLogFile);
        std::fflush(appLogFile);
    }
    va_end(fileArgs);
    va_end(args);
}
