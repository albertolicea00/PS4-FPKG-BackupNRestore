#pragma once

// Diagnostic log. Every line carries the time since start (ms) and the thread
// name. The log is written to the console's data folder and, once a writable
// USB is found, mirrored to <usb>/PS4-FPKG-Backup-n-Restore/app.log so it can
// be read on a PC without FTP.
//
// appLog() never touches the disk: it formats the line and queues it. A
// writer thread drains the queue every 100 ms with one flush per batch, so
// logging cannot stall the render loop even when the USB is slow.

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

inline FILE* appLogFile = nullptr;
inline FILE* appLogMirrorFile = nullptr;
inline std::string appLogMirrorPath;
inline std::string appLogMainPath;
inline std::mutex appLogFileMutex;   // guards the FILE pointers and paths
inline std::mutex appLogQueueMutex;  // guards the pending lines
inline std::condition_variable appLogWake;
inline std::deque<std::string> appLogQueue;
inline std::size_t appLogDropped = 0;
inline std::thread appLogWriter;
inline std::atomic<bool> appLogRunning{false};
inline std::atomic<bool> appLogStopping{false};
inline thread_local const char* appLogThreadName = "main";
inline const auto appLogStart = std::chrono::steady_clock::now();
// Raw descriptor of the main log, readable from a signal handler.
inline std::atomic<int> appLogFd{-1};
constexpr std::size_t AppLogMaxQueued = 20000;
// Set by the platform layer: opening files on USB may need escalated rights.
inline void (*appLogPrivilegeHook)(bool enter) = nullptr;

inline void appLogSetThreadName(const char* name) { appLogThreadName = name; }

inline unsigned long long appLogMillis() {
    return static_cast<unsigned long long>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - appLogStart).count());
}

// Writes queued lines; caller holds appLogFileMutex.
inline void appLogWriteBatch(std::deque<std::string>& batch) {
    if (batch.empty()) return;
    for (const auto& line : batch) {
        std::fputs(line.c_str(), stderr);
        if (appLogFile) std::fputs(line.c_str(), appLogFile);
        if (appLogMirrorFile && std::fputs(line.c_str(), appLogMirrorFile) < 0) {
            // The USB was probably removed; stop mirroring instead of failing every line.
            std::fclose(appLogMirrorFile);
            appLogMirrorFile = nullptr;
            appLogMirrorPath.clear();
        }
    }
    if (appLogFile) std::fflush(appLogFile);
    if (appLogMirrorFile && std::fflush(appLogMirrorFile) != 0) {
        std::fclose(appLogMirrorFile);
        appLogMirrorFile = nullptr;
        appLogMirrorPath.clear();
    }
    batch.clear();
}

inline std::deque<std::string> appLogTakeQueue() {
    std::deque<std::string> batch;
    std::lock_guard<std::mutex> lock(appLogQueueMutex);
    batch.swap(appLogQueue);
    if (appLogDropped > 0) {
        char line[128];
        std::snprintf(line, sizeof(line), "[%9llu ms][log] %zu lines dropped (queue full)\n", appLogMillis(), appLogDropped);
        batch.emplace_front(line);
        appLogDropped = 0;
    }
    return batch;
}

inline void appLogDrain() {
    std::deque<std::string> batch = appLogTakeQueue();
    std::lock_guard<std::mutex> lock(appLogFileMutex);
    appLogWriteBatch(batch);
}

inline void appLogApplyMirror();
constexpr long AppLogRotateBytes = 2 * 1024 * 1024;

inline void appLogOpen() {
#ifdef PS4_BUILD
    mkdir("/data/PS4-FPKG-Backup-n-Restore", 0777);
    appLogMainPath = "/data/PS4-FPKG-Backup-n-Restore/app.log";
#else
    appLogMainPath = "fpkg-manager.log";
#endif
    {
        std::lock_guard<std::mutex> lock(appLogFileMutex);
        // Keep the log bounded: past 2 MB the previous file becomes app.old.log.
        struct stat info{};
        if (stat(appLogMainPath.c_str(), &info) == 0 && info.st_size > AppLogRotateBytes) {
            const std::string old = appLogMainPath.substr(0, appLogMainPath.size() - 4) + ".old.log";
            std::remove(old.c_str());
            std::rename(appLogMainPath.c_str(), old.c_str());
        }
        appLogFile = std::fopen(appLogMainPath.c_str(), "ab");
        if (appLogFile) {
            appLogFd = fileno(appLogFile);
            std::fprintf(appLogFile, "\n=============== PS4 FPKG Backup & Restore session ===============\n");
            std::fflush(appLogFile);
        }
    }
    appLogStopping = false;
    appLogRunning = true;
    appLogWriter = std::thread([] {
        appLogSetThreadName("log-writer");
        while (!appLogStopping) {
            {
                std::unique_lock<std::mutex> lock(appLogQueueMutex);
                appLogWake.wait_for(lock, std::chrono::milliseconds(100), [] { return appLogStopping.load(); });
            }
            appLogDrain();
            appLogApplyMirror();
        }
        appLogDrain();
    });
}

inline void appLogClose() {
    if (appLogRunning.exchange(false)) {
        appLogStopping = true;
        appLogWake.notify_all();
        if (appLogWriter.joinable()) appLogWriter.join();
    }
    appLogDrain();
    std::lock_guard<std::mutex> lock(appLogFileMutex);
    appLogFd = -1;
    if (appLogMirrorFile) {
        std::fclose(appLogMirrorFile);
        appLogMirrorFile = nullptr;
    }
    if (appLogFile) {
        std::fclose(appLogFile);
        appLogFile = nullptr;
    }
}

inline void appLog(const char* format, ...) {
    char message[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    char line[2200];
    std::snprintf(line, sizeof(line), "[%9llu ms][%s] %s\n", appLogMillis(), appLogThreadName, message);
    if (!appLogRunning) {
        // No writer thread (unit tests, or after shutdown): write straight away.
        std::lock_guard<std::mutex> lock(appLogFileMutex);
        std::fputs(line, stderr);
        if (appLogFile) {
            std::fputs(line, appLogFile);
            std::fflush(appLogFile);
        }
        return;
    }
#ifdef PS4_BUILD
    // The first seconds go straight to the file, one write per line, so a crash during
    // startup keeps every line written before it instead of losing the queued batch.
    if (appLogMillis() < 15000) {
        const int fd = appLogFd.load();
        if (fd >= 0) {
            const ssize_t written = write(fd, line, std::strlen(line));
            (void)written;
            return;
        }
    }
#endif
    std::lock_guard<std::mutex> lock(appLogQueueMutex);
    if (appLogQueue.size() >= AppLogMaxQueued) {
        ++appLogDropped;
        return;
    }
    appLogQueue.emplace_back(line);
}

// Mirror changes are requested by the UI thread and carried out by the writer
// thread, so copying the log to a slow USB never blocks rendering.
inline std::mutex appLogMirrorMutex;
inline bool appLogMirrorPending = false;
inline std::string appLogMirrorRequest; // empty: stop mirroring

// Writer thread (or shutdown): applies a pending mirror request. The main log
// so far is copied first, so the USB file holds this console's full history.
inline void appLogApplyMirror() {
    std::string target;
    {
        std::lock_guard<std::mutex> lock(appLogMirrorMutex);
        if (!appLogMirrorPending) return;
        appLogMirrorPending = false;
        target = appLogMirrorRequest;
    }
    std::lock_guard<std::mutex> lock(appLogFileMutex);
    if (target == appLogMirrorPath && (appLogMirrorFile || target.empty())) return;
    if (appLogMirrorFile) {
        std::fclose(appLogMirrorFile);
        appLogMirrorFile = nullptr;
    }
    appLogMirrorPath.clear();
    if (target.empty()) return;
    if (appLogPrivilegeHook) appLogPrivilegeHook(true);
    mkdir(target.substr(0, target.find_last_of('/')).c_str(), 0777);
    FILE* out = std::fopen(target.c_str(), "wb");
    if (appLogPrivilegeHook) appLogPrivilegeHook(false);
    if (!out) return;
    if (appLogFile) std::fflush(appLogFile);
    if (FILE* in = std::fopen(appLogMainPath.c_str(), "rb")) {
        char buffer[16384];
        std::size_t got = 0;
        while ((got = std::fread(buffer, 1, sizeof(buffer), in)) > 0) std::fwrite(buffer, 1, got, out);
        std::fclose(in);
    }
    char line[512];
    std::snprintf(line, sizeof(line), "[%9llu ms][log] log mirrored to %s\n", appLogMillis(), target.c_str());
    std::fputs(line, out);
    std::fflush(out);
    if (appLogFile) {
        std::fputs(line, appLogFile);
        std::fflush(appLogFile);
    }
    appLogMirrorFile = out;
    appLogMirrorPath = target;
}

inline void appLogMirrorTo(const std::string& usbRoot) {
    std::lock_guard<std::mutex> lock(appLogMirrorMutex);
    const std::string target = usbRoot + "/PS4-FPKG-Backup-n-Restore/app.log";
    if (!appLogMirrorPending && appLogMirrorRequest == target) return;
    appLogMirrorRequest = target;
    appLogMirrorPending = true;
}

inline void appLogStopMirror() {
    std::lock_guard<std::mutex> lock(appLogMirrorMutex);
    if (!appLogMirrorPending && appLogMirrorRequest.empty()) return;
    appLogMirrorRequest.clear();
    appLogMirrorPending = true;
}

inline std::string appLogMirrorTarget() {
    std::lock_guard<std::mutex> lock(appLogMirrorMutex);
    return appLogMirrorRequest;
}

// Async-signal-safe: raw write() of a fixed message to the main log only.
// Lines still queued (at most ~100 ms worth) may be lost on a crash.
inline void appLogFromSignal(const char* message) {
    const int fd = appLogFd.load();
    if (fd < 0) return;
    const ssize_t ignored = write(fd, message, std::strlen(message));
    (void)ignored;
}
