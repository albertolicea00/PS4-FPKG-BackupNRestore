#include "platform.h"

#include "fs.h"
#include "log.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

#ifdef PS4_BUILD
#include <orbis/AppInstUtil.h>
#include <orbis/SystemService.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include <sqlite3.h>

// OpenOrbis declares sceLncUtilLaunchApp and LncAppParam (same layout as
// Itemzflow utils.h); sceLncUtilGetAppId is declared as in Itemzflow utils.h.
extern "C" int sceLncUtilGetAppId(const char* tid);
#endif

namespace platform {
namespace {
bool jailbreakActive = false;
#ifdef PS4_BUILD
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

bool init(std::string& error) {
#ifdef PS4_BUILD
    // Same mechanism as Itemzflow main.cpp: load jb.prx and call jailbreak_me().
    const char* prx = "/app0/assets/jb.prx";
    const int module = static_cast<int>(sceKernelLoadStartModule(prx, 0, nullptr, 0, nullptr, nullptr));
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
    const int result = reinterpret_cast<int (*)(void)>(jailbreak)();
    if (result != 0) {
        error = "jailbreak_me failed; GoldHEN must be running";
        return false;
    }
    jailbreakActive = true;
    appLog("jailbreak active");
    return true;
#else
    (void)error;
    jailbreakActive = true;
    return true;
#endif
}

void shutdown() {
#ifdef PS4_BUILD
    if (appInstInitialized) {
        sceAppInstUtilTerminate();
        appInstInitialized = false;
    }
    if (jailbreakActive && rejailFunction) {
        rejailFunction();
        appLog("process rejailed");
    }
#endif
    jailbreakActive = false;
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

bool usbMounted(int index) {
    if (index < 0 || index >= UsbSlots) return false;
#ifdef PS4_BUILD
    // Adapted from Itemzflow utils.cpp sceShellCoreUtilIsUsbMassStorageMounted_func:
    // poll the SceAutoMountUsbMass event flag and test the device bit.
    OrbisKernelEventFlag flag = nullptr;
    if (sceKernelOpenEventFlag(&flag, "SceAutoMountUsbMass") != 0) return false;
    uint64_t bits = 0;
    sceKernelPollEventFlag(flag, 0xFFFFFFF, 0x02 /* SCE_KERNEL_EVF_WAITMODE_OR */, &bits);
    sceKernelCloseEventFlag(flag);
    return ((bits >> index) & 1u) != 0 && fs::isDirectory("/mnt/usb" + std::to_string(index));
#else
    return fs::isDirectory(path("/mnt/usb" + std::to_string(index)));
#endif
}

int systemConfirmButton() {
#ifdef PS4_BUILD
    int32_t value = -1;
    if (sceSystemServiceParamGetInt(ORBIS_SYSTEM_SERVICE_PARAM_ID_ENTER_BUTTON_ASSIGN, &value) != 0) return -1;
    return value == ORBIS_SYSTEM_PARAM_ENTER_BUTTON_ASSIGN_CROSS ? 1 : 0;
#else
    return -1;
#endif
}

std::vector<DlcRecord> dlcRecords(const std::string& titleId) {
    std::vector<DlcRecord> records;
#ifdef PS4_BUILD
    // Same query as Itemzflow libdumper common.cpp query_dlc_database, but opened
    // read-only and with a bound parameter instead of string concatenation.
    sqlite3* db = nullptr;
    if (sqlite3_open_v2("/system_data/priv/mms/addcont.db", &db, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
        appLog("addcont.db unavailable: %s", db ? sqlite3_errmsg(db) : "open failed");
        if (db) sqlite3_close(db);
        return records;
    }
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db, "SELECT dir_name, title, content_id FROM addcont WHERE title_id=?1;",
                           -1, &statement, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(statement, 1, titleId.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(statement) == SQLITE_ROW) {
            const auto* dir = reinterpret_cast<const char*>(sqlite3_column_text(statement, 0));
            const auto* title = reinterpret_cast<const char*>(sqlite3_column_text(statement, 1));
            const auto* content = reinterpret_cast<const char*>(sqlite3_column_text(statement, 2));
            if (dir && title && content) records.push_back({dir, title, content});
        }
        sqlite3_finalize(statement);
    } else {
        appLog("addcont.db query failed: %s", sqlite3_errmsg(db));
    }
    sqlite3_close(db);
#else
    (void)titleId;
#endif
    return records;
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
    return true;
#else
    exists = fs::isDirectory(path("/user/app/" + titleId));
    return true;
#endif
}

} // namespace platform
