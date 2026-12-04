#include "dump_adapter.h"

#include "fs.h"
#include "log.h"
#include "platform.h"

#include <mutex>
#include <string>

#ifdef PS4_BUILD
#include <tuple>
#include <vector>
#include "../third_party/itemzflow/libdumper/include/dumper.h"

namespace {
std::mutex progressMutex;
std::function<void(int, const std::string&)> progressSink;
int lastPercent = 0;
}

// --- Symbols libdumper expects from its host application -------------------
// libdumper reports progress through the system message dialog API. This app
// draws its own UI, so these definitions forward the values to the active
// operation instead of the dialog.
extern "C" {
int sceMsgDialogUpdateStatus(void) { return 2; /* COMMON_DIALOG_STATUS_RUNNING */ }
int32_t sceMsgDialogProgressBarSetValue(int, int rate) {
    std::lock_guard<std::mutex> lock(progressMutex);
    lastPercent = rate;
    return 0;
}
int32_t sceMsgDialogProgressBarSetMsg(int, const char* message) {
    std::lock_guard<std::mutex> lock(progressMutex);
    if (progressSink) progressSink(lastPercent, message ? message : "");
    return 0;
}
}

// Itemzflow utils.cpp usbpath(): first mounted USB index, or -1 as unsigned.
unsigned int usbpath() {
    for (int i = 0; i < platform::UsbSlots; ++i)
        if (platform::usbMounted(i)) return static_cast<unsigned int>(i);
    return static_cast<unsigned int>(-1);
}

// libdumper opens Itemzflow's progress dialog before writing the GP4 project.
int progstart(const char* format, ...) {
    std::lock_guard<std::mutex> lock(progressMutex);
    if (progressSink && format) progressSink(lastPercent, format);
    return 0;
}

// libdumper asks whether to generate the GP4 project used for repackaging.
// The dump is only useful for repackaging with it, so the answer is always yes.
int Confirmation_Msg(std::string message) {
    appLog("dumper question answered yes: %s", message.c_str());
    return YES;
}
#endif

bool gameImageMounted(const std::string& titleId) {
#ifdef PS4_BUILD
    return fs::isRegularFile("/mnt/sandbox/pfsmnt/" + titleId + "-app0-nest/pfs_image.dat");
#else
    (void)titleId;
    return false;
#endif
}

bool dumpOutputExists(const DumpRequest& request) {
    // Output folder names from libdumper dump.cpp (__dump and dump_dlc).
    const std::string base = fs::join(request.outputRoot, request.titleId);
    const bool baseWanted = request.mode == DumpMode::All || request.mode == DumpMode::Base ||
                            request.mode == DumpMode::Remaster;
    const bool patchWanted = request.mode == DumpMode::Patch || (request.mode == DumpMode::All && request.hasPatch);
    if (baseWanted && fs::exists(base)) return true;
    if (patchWanted && fs::exists(base + "-patch")) return true;
    if (request.mode == DumpMode::AddOns || (request.mode == DumpMode::All && request.hasAddOns)) {
        std::vector<fs::DirEntry> entries;
        if (fs::list(request.outputRoot, entries)) {
            for (const auto& entry : entries)
                if (entry.name.rfind(request.titleId + "-DLC-", 0) == 0) return true;
        }
    }
    return false;
}

DumpOutcome runDump(const DumpRequest& request, const std::function<void(int, const std::string&)>& progress) {
#ifdef PS4_BUILD
    if (!gameImageMounted(request.titleId)) return DumpOutcome::NotRunning;
    if (dumpOutputExists(request)) return DumpOutcome::OutputExists;
    if (!fs::makeDirectories(request.outputRoot)) return DumpOutcome::Failed;

    {
        std::lock_guard<std::mutex> lock(progressMutex);
        progressSink = progress;
        lastPercent = 0;
    }
    Dumper_Options options;
    options.title_id = request.titleId.c_str();
    options.dump_path = request.outputRoot.c_str();
    options.title = request.title.c_str();

    // Mode routing ported from Itemzflow sig_handler.cpp Dump_w_opts.
    bool ok = false;
    switch (request.mode) {
        case DumpMode::All: {
            if (request.hasAddOns) {
                options.opt = ADDITIONAL_CONTENT_DATA;
                if (!Dumper(options)) appLog("dump %s: add-on dump failed", request.titleId.c_str());
            }
            options.opt = BASE_GAME;
            bool base = Dumper(options);
            if (!base) {
                appLog("dump %s: base failed, trying remaster", request.titleId.c_str());
                options.opt = REMASTER;
                base = Dumper(options);
            }
            ok = base;
            if (base && request.hasPatch) {
                options.opt = GAME_PATCH;
                ok = Dumper(options);
            }
            break;
        }
        case DumpMode::Base: options.opt = BASE_GAME; ok = Dumper(options); break;
        case DumpMode::Patch: options.opt = GAME_PATCH; ok = Dumper(options); break;
        case DumpMode::Remaster: options.opt = REMASTER; ok = Dumper(options); break;
        case DumpMode::AddOns: options.opt = ADDITIONAL_CONTENT_DATA; ok = Dumper(options); break;
    }
    {
        std::lock_guard<std::mutex> lock(progressMutex);
        progressSink = nullptr;
    }
    appLog("dump %s mode %d: %s", request.titleId.c_str(), static_cast<int>(request.mode), ok ? "ok" : "failed");
    return ok ? DumpOutcome::Done : DumpOutcome::Failed;
#else
    (void)request;
    (void)progress;
    return DumpOutcome::Unavailable;
#endif
}
