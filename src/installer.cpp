#include "installer.h"

#include "log.h"

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <thread>

#ifdef PS4_BUILD
// Structures and prototypes from Itemzflow itemzflow/include/installpkg.h
// (GPL-3.0, revision 4013e1ef188672db63346fef4221b1d8f4f13f02).
extern "C" {
enum bgft_task_option_t {
    BGFT_TASK_OPTION_NONE = 0x0,
    BGFT_TASK_OPTION_INVISIBLE = 0x2,
    BGFT_TASK_OPTION_DISABLE_CDN_QUERY_PARAM = 0x10000,
};
struct bgft_download_param {
    int user_id;
    int entitlement_type;
    const char* id;
    const char* content_url;
    const char* content_ex_url;
    const char* content_name;
    const char* icon_path;
    const char* sku_id;
    enum bgft_task_option_t option;
    const char* playgo_scenario_id;
    const char* release_date;
    const char* package_type;
    const char* package_sub_type;
    unsigned long package_size;
};
struct bgft_download_param_ex {
    struct bgft_download_param param;
    unsigned int slot;
};
struct bgft_init_params {
    void* heap;
    size_t heapSize;
};
struct SceBgftTaskProgress {
    unsigned int bits;
    int error_result;
    unsigned long length;
    unsigned long transferred;
    unsigned long lengthTotal;
    unsigned long transferredTotal;
    unsigned int numIndex;
    unsigned int numTotal;
    unsigned int restSec;
    unsigned int restSecTotal;
    int preparingPercent;
    int localCopyPercent;
};
int sceBgftServiceInit(struct bgft_init_params* params);
int sceBgftServiceTerm(void);
int sceBgftServiceIntDownloadRegisterTaskByStorageEx(struct bgft_download_param_ex* params, int* task_id);
int sceBgftServiceDownloadStartTask(int task_id);
int sceBgftServiceDownloadGetProgress(int task_id, SceBgftTaskProgress* progress);
int sceAppInstUtilInitialize(void);
int sceAppInstUtilTerminate(void);
int sceAppInstUtilGetTitleIdFromPkg(const char* pkg_path, char* title_id, int* is_app);
int sceAppInstUtilAppExists(const char* title_id, int* exists);
}

namespace {
constexpr size_t BgftHeapSize = 1 * 1024 * 1024;  // as in Itemzflow
constexpr std::uint32_t ErrAlreadyExists1 = 0x80990088;
constexpr std::uint32_t ErrAlreadyExists2 = 0x80990015;
constexpr std::uint32_t ErrAlreadyQueued = 0x80990086;
constexpr auto PollInterval = std::chrono::milliseconds(250);
constexpr auto StallTimeout = std::chrono::minutes(10);
}
#endif

InstallService::InstallService() = default;

InstallService::~InstallService() { shutdown(); }

bool InstallService::ready(std::uint32_t& errorCode) {
#ifdef PS4_BUILD
    if (!appInst) {
        const int result = sceAppInstUtilInitialize();
        if (result != 0) {
            errorCode = static_cast<std::uint32_t>(result);
            appLog("sceAppInstUtilInitialize: 0x%08X", errorCode);
            return false;
        }
        appInst = true;
        appLog("bgft: AppInstUtil initialized");
    }
    if (!bgft) {
        heap = std::calloc(1, BgftHeapSize);
        if (!heap) {
            errorCode = 0;
            return false;
        }
        bgft_init_params params{heap, BgftHeapSize};
        const int result = sceBgftServiceInit(&params);
        if (result != 0) {
            errorCode = static_cast<std::uint32_t>(result);
            appLog("sceBgftServiceInit: 0x%08X", errorCode);
            std::free(heap);
            heap = nullptr;
            return false;
        }
        bgft = true;
        appLog("bgft: service initialized (heap %zu bytes)", BgftHeapSize);
    }
    return true;
#else
    errorCode = 0;
    return false;
#endif
}

void InstallService::shutdown() {
#ifdef PS4_BUILD
    if (bgft) {
        const int result = sceBgftServiceTerm();
        if (result != 0) appLog("sceBgftServiceTerm: 0x%08X", static_cast<unsigned>(result));
        bgft = false;
    }
    if (heap) {
        std::free(heap);
        heap = nullptr;
    }
    if (appInst) {
        sceAppInstUtilTerminate();
        appInst = false;
    }
#endif
}

InstallOutcome InstallService::install(const std::string& path, const std::string& displayName, bool isApp,
                                       bool isPatchOrAddOn,
                                       const std::function<void(const InstallProgress&)>& progress,
                                       std::uint32_t& errorCode) {
    errorCode = 0;
#ifdef PS4_BUILD
    if (!ready(errorCode)) return InstallOutcome::Unavailable;

    char titleId[16]{};
    int appFlag = 0;
    int result = sceAppInstUtilGetTitleIdFromPkg(path.c_str(), titleId, &appFlag);
    appLog("bgft: GetTitleIdFromPkg(%s) = 0x%08X title_id=%s is_app=%d", path.c_str(), static_cast<unsigned>(result), titleId, appFlag);
    if (result != 0) {
        errorCode = static_cast<std::uint32_t>(result);
        return InstallOutcome::Failed;
    }

    int exists = 0;
    const int existsResult = sceAppInstUtilAppExists(titleId, &exists);
    const bool existsKnown = existsResult == 0;
    appLog("bgft: AppExists(%s) = 0x%08X exists=%d (package is_app=%d patch_or_addon=%d)", titleId,
           static_cast<unsigned>(existsResult), exists, isApp ? 1 : 0, isPatchOrAddOn ? 1 : 0);
    // Itemzflow refuses a patch whose base is missing; the same applies to add-ons.
    if (isPatchOrAddOn && existsKnown && !exists) return InstallOutcome::BaseMissing;
    // Itemzflow offers to uninstall an installed base game and retry. This app
    // never does: an installed base is reported and left alone.
    if (isApp && existsKnown && exists) return InstallOutcome::AlreadyInstalled;

    const std::string contentName = "FPKG Backup & Restore: " + displayName;
    bgft_download_param_ex params;
    std::memset(&params, 0, sizeof(params));
    params.param.entitlement_type = 5;
    params.param.id = "";
    params.param.content_url = path.c_str();
    params.param.content_name = contentName.c_str();
    params.param.icon_path = "/update/fakepic.png";
    params.param.playgo_scenario_id = "0";
    params.param.option = BGFT_TASK_OPTION_DISABLE_CDN_QUERY_PARAM;
    params.slot = 0;

    int task = -1;
    result = sceBgftServiceIntDownloadRegisterTaskByStorageEx(&params, &task);
    const auto code = static_cast<std::uint32_t>(result);
    appLog("bgft: RegisterTaskByStorageEx(%s, name='%s') = 0x%08X task=%d", path.c_str(), contentName.c_str(), code, task);
    if (code == ErrAlreadyExists1 || code == ErrAlreadyExists2) {
        errorCode = code;
        return InstallOutcome::AlreadyInstalled;
    }
    if (code == ErrAlreadyQueued) {
        errorCode = code;
        return InstallOutcome::Busy;
    }
    if (result != 0) {
        errorCode = code;
        return InstallOutcome::Failed;
    }
    appLog("install %s: task 0x%08X", path.c_str(), static_cast<unsigned>(task));
    result = sceBgftServiceDownloadStartTask(task);
    appLog("bgft: StartTask(%d) = 0x%08X", task, static_cast<unsigned>(result));
    if (result != 0) {
        errorCode = static_cast<std::uint32_t>(result);
        return InstallOutcome::Failed;
    }

    InstallProgress state;
    state.started = true;
    if (progress) progress(state);
    auto lastChange = std::chrono::steady_clock::now();
    for (;;) {
        std::this_thread::sleep_for(PollInterval);
        SceBgftTaskProgress info;
        std::memset(&info, 0, sizeof(info));
        result = sceBgftServiceDownloadGetProgress(task, &info);
        if (result != 0) {
            appLog("bgft: GetProgress(%d) = 0x%08X", task, static_cast<unsigned>(result));
            errorCode = static_cast<std::uint32_t>(result);
            return InstallOutcome::Failed;
        }
        if (info.error_result != 0) {
            appLog("bgft: task %d error_result=0x%08X transferred=%lu length=%lu", task, static_cast<unsigned>(info.error_result),
                   info.transferred, info.length);
            errorCode = static_cast<std::uint32_t>(info.error_result);
            return InstallOutcome::Failed;
        }
        if (info.transferred != state.transferred || info.length != state.length)
            lastChange = std::chrono::steady_clock::now();
        state.transferred = info.transferred;
        state.length = info.length;
        if (progress) progress(state);
        if (info.length > 0 && info.transferred >= info.length) {
            appLog("bgft: task %d transfer complete: %lu of %lu bits=0x%X", task, info.transferred, info.length, info.bits);
            break;
        }
        if (std::chrono::steady_clock::now() - lastChange > StallTimeout) {
            appLog("bgft: task %d stalled at %lu of %lu", task, info.transferred, info.length);
            return InstallOutcome::Stalled;
        }
    }

    if (isApp) {
        // Confirm the title is registered before calling it installed.
        for (int attempt = 0; attempt < 40; ++attempt) {
            exists = 0;
            if (sceAppInstUtilAppExists(titleId, &exists) == 0 && exists) {
                appLog("bgft: %s registered after %d checks", titleId, attempt + 1);
                return InstallOutcome::Installed;
            }
            std::this_thread::sleep_for(PollInterval);
        }
        appLog("install %s: transfer finished but the title is not registered yet", path.c_str());
        return InstallOutcome::Stalled;
    }
    return InstallOutcome::Installed;
#else
    (void)path;
    (void)displayName;
    (void)isApp;
    (void)isPatchOrAddOn;
    (void)progress;
    return InstallOutcome::Unavailable;
#endif
}
