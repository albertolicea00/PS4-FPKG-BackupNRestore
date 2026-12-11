#include "platform.h"

#include "fs.h"
#include "log.h"

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <map>
#include <mutex>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef PS4_BUILD
#include <orbis/AppInstUtil.h>
#include <orbis/SystemService.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include <sqlite3.h>

// OpenOrbis declares sceLncUtilLaunchApp and LncAppParam (same layout as
// Itemzflow utils.h); sceLncUtilGetAppId is declared as in Itemzflow utils.h.
extern "C" int sceLncUtilGetAppId(const char* tid);
extern "C" int sysctlbyname(const char* name, void* oldp, size_t* oldlenp, const void* newp, size_t newlen);
#endif

namespace platform {
namespace {
// True while the process runs with escalated credentials. Read by the signal
// handler, so atomic.
std::atomic<bool> jailbreakActive{false};
bool consoleAccessAvailable = false;
std::mutex privilegeMutex;
int privilegeDepth = 0;
#ifdef PS4_BUILD
int (*jailbreakFunction)(void) = nullptr;
int (*rejailFunction)(void) = nullptr;
bool appInstInitialized = false;

bool ensureAppInst() {
    if (appInstInitialized) return true;
    const int result = sceAppInstUtilInitialize();
    if (result != 0) {
        appLog("sceAppInstUtilInitialize failed: 0x%08X", static_cast<unsigned>(result));
        return false;
    }
    appInstInitialized = true;
    return true;
}
#endif
}

#ifdef PS4_BUILD
namespace {
std::atomic<bool> exiting{false};

// A jailbroken process must restore its original credentials before it ends;
// otherwise the kernel hangs tearing it down and the console has to be forced
// off. Itemzflow does the same in sig_handler.cpp (SIG_Handler → Exit_Success):
// rejail, then leave through sceSystemServiceLoadExec("exit").
// Only async-signal-safe work here: no logging (the log mutex may be held).
void exitSignal(int signal) {
    if (exiting.exchange(true)) return;
    char message[96] = "SIGNAL xx received: rejailing and exiting\n";
    message[7] = static_cast<char>('0' + (signal / 10) % 10);
    message[8] = static_cast<char>('0' + signal % 10);
    appLogFromSignal(message);
    if (jailbreakActive && rejailFunction) {
        const int result = rejailFunction();
        appLogFromSignal(result == 0 ? "SIGNAL rejail ok\n" : "SIGNAL rejail returned an error\n");
    } else {
        appLogFromSignal("SIGNAL no jailbreak to undo\n");
    }
    jailbreakActive = false;
    appLogFromSignal("SIGNAL calling sceSystemServiceLoadExec(exit)\n");
    sceSystemServiceLoadExec("exit", nullptr);
    appLogFromSignal("SIGNAL LoadExec returned; _exit\n");
    _exit(0);
}

void installExitHandlers() {
    struct sigaction action{};
    action.sa_handler = exitSignal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    // Close requests from the system and fatal faults. SIGSTOP/SIGCONT are the
    // suspend/resume notifications and must keep their default behavior.
    const int signals[] = {SIGQUIT, SIGTERM, SIGINT, SIGHUP, SIGABRT, SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGSYS};
    for (const int signal : signals) sigaction(signal, &action, nullptr);
}
}
#endif

// Credentials are per process, so nested scopes on any thread share one
// counter: the first entry jailbreaks, the last exit rejails. Outside every
// scope the app runs in its normal sandbox, which is what the system expects
// when it closes the app (see docs/decisions/0003-scoped-jailbreak.md).
void enterPrivileged() {
    std::lock_guard<std::mutex> lock(privilegeMutex);
    if (privilegeDepth++ > 0) return;
#ifdef PS4_BUILD
    if (!jailbreakFunction) return;
    const int result = jailbreakFunction();
    jailbreakActive = result == 0;
    if (std::strcmp(appLogThreadName, "usb-watch") != 0)
        appLog("privilege: jailbreak on (%s) = %d", appLogThreadName, result);
#endif
}

void leavePrivileged() {
    std::lock_guard<std::mutex> lock(privilegeMutex);
    if (privilegeDepth == 0 || --privilegeDepth > 0) return;
#ifdef PS4_BUILD
    if (!jailbreakActive || !rejailFunction) return;
    const int result = rejailFunction();
    jailbreakActive = false;
    if (std::strcmp(appLogThreadName, "usb-watch") != 0)
        appLog("privilege: jailbreak off (%s) = %d", appLogThreadName, result);
#endif
}

JailbreakScope::JailbreakScope() { enterPrivileged(); }
JailbreakScope::~JailbreakScope() { leavePrivileged(); }

bool init(std::string& error) {
#ifdef PS4_BUILD
    // Same mechanism as Itemzflow main.cpp: load jb.prx and call jailbreak_me().
    const char* prx = "/app0/assets/jb.prx";
    appLog("jailbreak: uid before=%d", static_cast<int>(getuid()));
    const int module = static_cast<int>(sceKernelLoadStartModule(prx, 0, nullptr, 0, nullptr, nullptr));
    appLog("jailbreak: sceKernelLoadStartModule(%s) = 0x%08X", prx, static_cast<unsigned>(module));
    if (module < 0) {
        char buffer[96];
        std::snprintf(buffer, sizeof(buffer), "Unable to load %s (0x%08X)", prx, static_cast<unsigned>(module));
        error = buffer;
        return false;
    }
    void* jailbreak = nullptr;
    void* rejail = nullptr;
    if (sceKernelDlsym(module, "jailbreak_me", &jailbreak) < 0 || !jailbreak) {
        error = "jailbreak_me symbol missing from jb.prx";
        return false;
    }
    if (sceKernelDlsym(module, "rejail_multi", &rejail) >= 0) rejailFunction = reinterpret_cast<int (*)(void)>(rejail);
    appLog("jailbreak: jailbreak_me=%p rejail_multi=%p", jailbreak, rejail);
    if (!rejailFunction) {
        // Without rejail the app could not return to its sandbox before closing.
        error = "rejail_multi symbol missing from jb.prx";
        return false;
    }
    appLog("jailbreak: installing exit handlers");
    installExitHandlers();
    // Check once that escalation works, then return to the sandbox right away.
    appLog("jailbreak: calling jailbreak_me()");
    const int result = reinterpret_cast<int (*)(void)>(jailbreak)();
    appLog("jailbreak: test jailbreak_me() = %d, uid during=%d", result, static_cast<int>(getuid()));
    if (result != 0) {
        error = "jailbreak_me failed; GoldHEN must be running";
        return false;
    }
    appLog("jailbreak: calling rejail_multi()");
    const int rejailed = rejailFunction();
    appLog("jailbreak: test rejail_multi() = %d, uid after=%d", rejailed, static_cast<int>(getuid()));
    jailbreakFunction = reinterpret_cast<int (*)(void)>(jailbreak);
    consoleAccessAvailable = true;
    // The log mirror opens files on the USB from its own thread.
    appLogPrivilegeHook = [](bool enter) { enter ? enterPrivileged() : leavePrivileged(); };
    appLog("jailbreak: available; used only inside JailbreakScope, exit handlers installed");
    return true;
#else
    (void)error;
    consoleAccessAvailable = true;
    return true;
#endif
}

void shutdown() {
#ifdef PS4_BUILD
    if (appInstInitialized) {
        sceAppInstUtilTerminate();
        appInstInitialized = false;
    }
    std::lock_guard<std::mutex> lock(privilegeMutex);
    appLog("shutdown: jailbroken=%d depth=%d", jailbreakActive ? 1 : 0, privilegeDepth);
    if (jailbreakActive && rejailFunction) {
        const int result = rejailFunction();
        appLog("shutdown: rejail_multi() = %d", result);
    }
    privilegeDepth = 0;
#endif
    jailbreakActive = false;
}

void exitToSystem() {
#ifdef PS4_BUILD
    // The clean way out: Remote PKG Installer v3.53 and Itemzflow both leave
    // through LoadExec("exit") so the launcher can unmount /app0 itself.
    if (jailbreakActive && rejailFunction) rejailFunction();
    jailbreakActive = false;
    sceSystemServiceLoadExec("exit", nullptr);
#endif
}

bool jailbroken() { return jailbreakActive; }

std::string path(const std::string& consolePath) {
#ifdef PS4_BUILD
    return consolePath;
#else
    const char* root = std::getenv("FPKG_SIM_ROOT");
    if (!root || !*root) return consolePath;
    return fs::join(root, consolePath);
#endif
}

#ifdef PS4_BUILD
namespace {
// Adapted from Itemzflow utils.cpp sceShellCoreUtilIsUsbMassStorageMounted_func:
// poll the SceAutoMountUsbMass event flag. Returns false when the flag cannot
// be opened from this process.
bool usbEventBits(uint64_t& bits, bool verbose) {
    OrbisKernelEventFlag flag = nullptr;
    const int opened = sceKernelOpenEventFlag(&flag, "SceAutoMountUsbMass");
    if (opened != 0) {
        if (verbose) appLog("usb: SceAutoMountUsbMass open failed 0x%08X", static_cast<unsigned>(opened));
        return false;
    }
    bits = 0;
    const int polled = sceKernelPollEventFlag(flag, 0xFFFFFFF, 0x02 /* SCE_KERNEL_EVF_WAITMODE_OR */, &bits);
    sceKernelCloseEventFlag(flag);
    if (verbose) appLog("usb: event flag poll 0x%08X bits 0x%llX", static_cast<unsigned>(polled),
                        static_cast<unsigned long long>(bits));
    return true;
}

// A mounted device is a directory on a different file system than /mnt.
bool isMountPoint(const std::string& root, bool verbose) {
    struct stat device{};
    struct stat parent{};
    const bool deviceOk = stat(root.c_str(), &device) == 0 && S_ISDIR(device.st_mode);
    const bool parentOk = stat("/mnt", &parent) == 0;
    const bool mounted = deviceOk && parentOk && device.st_dev != parent.st_dev;
    if (verbose && deviceOk)
        appLog("usb: %s dev=%llu /mnt dev=%llu mounted=%d", root.c_str(),
               static_cast<unsigned long long>(device.st_dev), static_cast<unsigned long long>(parent.st_dev),
               mounted ? 1 : 0);
    return mounted;
}
}
#endif

bool usbMounted(int index, bool verbose) {
    if (index < 0 || index >= UsbSlots) return false;
    const std::string root = path("/mnt/usb" + std::to_string(index));
#ifdef PS4_BUILD
    // The event flag is what Itemzflow uses, but it is not readable from every
    // process, so a mount-point check is used as well.
    uint64_t bits = 0;
    if (usbEventBits(bits, verbose && index == 0) && ((bits >> index) & 1u) && fs::isDirectory(root)) return true;
    return isMountPoint(root, verbose);
#else
    (void)verbose;
    return fs::isDirectory(root);
#endif
}

int systemConfirmButton() {
#ifdef PS4_BUILD
    int32_t value = -1;
    const int result = sceSystemServiceParamGetInt(ORBIS_SYSTEM_SERVICE_PARAM_ID_ENTER_BUTTON_ASSIGN, &value);
    appLog("system: enter button assign result=0x%08X value=%d", static_cast<unsigned>(result), value);
    if (result != 0) return -1;
    return value == ORBIS_SYSTEM_PARAM_ENTER_BUTTON_ASSIGN_CROSS ? 1 : 0;
#else
    return -1;
#endif
}

void logSystemInfo() {
#ifdef PS4_BUILD
    OrbisKernelSwVersion version{};
    version.Size = sizeof(version);
    const int swResult = sceKernelGetSystemSwVersion(&version);
    appLog("system: sw version result=0x%08X string='%.28s' value=0x%08X", static_cast<unsigned>(swResult),
           version.VersionString, version.Version);
    uint32_t lowerLimit = 0;
    size_t length = sizeof(lowerLimit);
    const int sysctlResult = sysctlbyname("machdep.lower_limit_upd_version", &lowerLimit, &length, nullptr, 0);
    appLog("system: machdep.lower_limit_upd_version result=%d value=0x%08X (Itemzflow's firmware source)",
           sysctlResult, lowerLimit);
    int32_t language = -1;
    const int languageResult = sceSystemServiceParamGetInt(1 /* language */, &language);
    appLog("system: language param result=0x%08X value=%d", static_cast<unsigned>(languageResult), language);
    int32_t user = -1;
    const int userResult = sceUserServiceGetForegroundUser(&user);
    appLog("system: foreground user result=0x%08X id=0x%08X", static_cast<unsigned>(userResult), user);
    appLog("system: pid=%d uid=%d gid=%d", static_cast<int>(getpid()), static_cast<int>(getuid()), static_cast<int>(getgid()));
    const char* probes[] = {"/user/app", "/mnt/ext0/user/app", "/mnt/ext1/user/app", "/user/patch", "/user/addcont",
                            "/system_data/priv/mms/addcont.db", "/system_data/priv/appmeta", "/user/appmeta",
                            "/mnt/sandbox/pfsmnt", "/data", "/mnt", "/app0/assets/jb.prx", "/app0/assets/dumper-lang.ini"};
    // Probe each path in the normal sandbox and with escalated rights, so the
    // log shows exactly which features need the jailbreak.
    for (int pass = 0; pass < 2; ++pass) {
        if (pass == 1) enterPrivileged();
        for (const char* probe : probes) {
            struct stat info{};
            const int result = stat(probe, &info);
            appLog("system: [%s] stat %s -> %d (errno %d) mode=0%o size=%lld dev=%llu", pass ? "jailbroken" : "sandbox",
                   probe, result, result ? errno : 0, result ? 0u : static_cast<unsigned>(info.st_mode),
                   result ? 0LL : static_cast<long long>(info.st_size),
                   result ? 0ULL : static_cast<unsigned long long>(info.st_dev));
        }
        if (pass == 1) leavePrivileged();
    }
#else
    appLog("system: desktop build, FPKG_SIM_ROOT=%s", std::getenv("FPKG_SIM_ROOT") ? std::getenv("FPKG_SIM_ROOT") : "(unset)");
#endif
}

namespace {
std::mutex dlcMutex;
std::map<std::string, std::vector<DlcRecord>> dlcByTitle;

#ifdef PS4_BUILD
// Same table and columns as Itemzflow libdumper common.cpp query_dlc_database.
// Tried from least to most invasive: an immutable read-only open with no file
// locking, a plain read-only open, then Itemzflow's own read-write open. Only a
// SELECT is ever run.
bool readAddonDatabase(std::map<std::string, std::vector<DlcRecord>>& out) {
    struct Attempt {
        const char* name;
        const char* path;
        int flags;
        const char* vfs;
    };
    const Attempt attempts[] = {
        {"immutable", "file:/system_data/priv/mms/addcont.db?immutable=1", SQLITE_OPEN_READONLY | SQLITE_OPEN_URI, "unix-none"},
        {"read-only", "/system_data/priv/mms/addcont.db", SQLITE_OPEN_READONLY, "unix-none"},
        {"itemzflow", "/system_data/priv/mms/addcont.db", SQLITE_OPEN_READWRITE, nullptr},
    };
    for (const auto& attempt : attempts) {
        sqlite3* db = nullptr;
        int result = sqlite3_open_v2(attempt.path, &db, attempt.flags, attempt.vfs);
        sqlite3_stmt* statement = nullptr;
        if (result == SQLITE_OK)
            result = sqlite3_prepare_v2(db, "SELECT title_id, dir_name, title, content_id FROM addcont;", -1, &statement, nullptr);
        if (result != SQLITE_OK) {
            appLog("addcont.db %s open failed: %s (code %d, errno %d)", attempt.name, db ? sqlite3_errmsg(db) : "no handle",
                   db ? sqlite3_extended_errcode(db) : result, db ? sqlite3_system_errno(db) : 0);
            if (statement) sqlite3_finalize(statement);
            if (db) sqlite3_close(db);
            continue;
        }
        std::size_t rows = 0;
        while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
            const auto* title = reinterpret_cast<const char*>(sqlite3_column_text(statement, 0));
            const auto* dir = reinterpret_cast<const char*>(sqlite3_column_text(statement, 1));
            const auto* name = reinterpret_cast<const char*>(sqlite3_column_text(statement, 2));
            const auto* content = reinterpret_cast<const char*>(sqlite3_column_text(statement, 3));
            if (title && dir && name && content) {
                out[title].push_back({dir, name, content});
                ++rows;
            }
        }
        const bool finished = result == SQLITE_DONE;
        if (!finished)
            appLog("addcont.db %s read stopped: %s (code %d, errno %d)", attempt.name, sqlite3_errmsg(db),
                   sqlite3_extended_errcode(db), sqlite3_system_errno(db));
        sqlite3_finalize(statement);
        sqlite3_close(db);
        if (finished) {
            appLog("addcont.db read with %s open: %zu add-ons", attempt.name, rows);
            return true;
        }
        out.clear();
    }
    return false;
}
#endif
}

void loadDlcDatabase() {
    std::map<std::string, std::vector<DlcRecord>> records;
#ifdef PS4_BUILD
    if (!readAddonDatabase(records)) appLog("addcont.db unavailable; add-ons found by folder scan only");
#endif
    std::lock_guard<std::mutex> lock(dlcMutex);
    dlcByTitle = std::move(records);
}

std::vector<DlcRecord> dlcRecords(const std::string& titleId) {
    std::lock_guard<std::mutex> lock(dlcMutex);
    const auto found = dlcByTitle.find(titleId);
    return found == dlcByTitle.end() ? std::vector<DlcRecord>{} : found->second;
}

unsigned int launchTitle(const std::string& titleId) {
#ifdef PS4_BUILD
    // Adapted from Itemzflow utils.cpp Launch_App without its repair dialogs.
    sceKernelLoadStartModule("/system/common/lib/libSceSystemService.sprx", 0, nullptr, 0, nullptr, nullptr);
    int32_t user = -1;
    sceUserServiceGetForegroundUser(&user);
    LncAppParam param{};
    param.size = sizeof(LncAppParam);
    param.user_id = static_cast<uint32_t>(user);
    param.app_opt = 0;
    param.crash_report = 0;
    param.LaunchAppCheck_flag = LaunchApp_SkipSystemUpdate;
    const uint32_t result = sceLncUtilLaunchApp(titleId.c_str(), nullptr, &param);
    appLog("launch %s -> 0x%08X", titleId.c_str(), result);
    return (result & 0x80000000u) ? result : 0;
#else
    (void)titleId;
    return 0x80020001u;
#endif
}

bool titleIsRunning(const std::string& titleId) {
#ifdef PS4_BUILD
    const int bigApp = sceSystemServiceGetAppIdOfBigApp();
    appLog("titleIsRunning(%s): big app id=0x%08X lnc app id=0x%08X", titleId.c_str(), static_cast<unsigned>(bigApp),
           static_cast<unsigned>(sceLncUtilGetAppId(titleId.c_str())));
    if ((bigApp & ~0xFFFFFF) != 0x60000000) return false;
    return sceLncUtilGetAppId(titleId.c_str()) == bigApp;
#else
    (void)titleId;
    return false;
#endif
}

bool appExists(const std::string& titleId, bool& exists) {
#ifdef PS4_BUILD
    if (!ensureAppInst()) return false;
    int32_t flag = 0;
    const int result = sceAppInstUtilAppExists(titleId.c_str(), &flag);
    if (result != 0) {
        appLog("sceAppInstUtilAppExists(%s) failed: 0x%08X", titleId.c_str(), static_cast<unsigned>(result));
        return false;
    }
    exists = flag != 0;
    appLog("appExists(%s) = %d", titleId.c_str(), exists ? 1 : 0);
    return true;
#else
    exists = fs::isDirectory(path("/user/app/" + titleId));
    return true;
#endif
}

} // namespace platform
