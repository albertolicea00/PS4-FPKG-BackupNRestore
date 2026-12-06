#include "operations.h"

#include "backup.h"
#include "fs.h"
#include "installer.h"
#include "log.h"
#include "platform.h"

#include <chrono>
#include <cstdio>

namespace {
using Clock = std::chrono::steady_clock;

// Measures throughput from bytes actually moved; reports nothing until enough
// time has passed for the figure to mean something.
class RateMeter {
public:
    void reset(std::uint64_t bytes) {
        start = last = Clock::now();
        lastBytes = bytes;
        rate = 0;
        hasRate = false;
    }
    void sample(std::uint64_t bytes) {
        const auto now = Clock::now();
        const double seconds = std::chrono::duration<double>(now - last).count();
        if (seconds < 1.0 || bytes < lastBytes) return;
        const double instant = static_cast<double>(bytes - lastBytes) / seconds;
        rate = hasRate ? rate * 0.7 + instant * 0.3 : instant;
        hasRate = std::chrono::duration<double>(now - start).count() >= 2.0;
        last = now;
        lastBytes = bytes;
    }
    bool known() const { return hasRate && rate > 0; }
    double value() const { return rate; }

private:
    Clock::time_point start;
    Clock::time_point last;
    std::uint64_t lastBytes = 0;
    double rate = 0;
    bool hasRate = false;
};

// Rate-limits progress lines in the log to one every five seconds.
class ProgressLog {
public:
    bool due() {
        const auto now = Clock::now();
        if (now < next) return false;
        next = now + std::chrono::seconds(5);
        return true;
    }

private:
    Clock::time_point next = Clock::now() + std::chrono::seconds(5);
};

std::string hex(std::uint32_t code) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "0x%08X", code);
    return buffer;
}

TextId copyMessage(CopyResult result) {
    switch (result) {
        case CopyResult::Copied: return TextId::MsgCopied;
        case CopyResult::Exists: return TextId::MsgExists;
        case CopyResult::Cancelled: return TextId::MsgCancelled;
        case CopyResult::SourceMissing: return TextId::MsgSourceMissing;
        case CopyResult::ReadFailed: return TextId::MsgReadFailed;
        case CopyResult::WriteFailed: return TextId::MsgWriteFailed;
        case CopyResult::DiskFull: return TextId::MsgDiskFull;
        case CopyResult::FileTooLarge: return TextId::MsgFileTooLarge;
        case CopyResult::Incomplete: return TextId::MsgIncomplete;
        case CopyResult::FinalizeFailed: return TextId::MsgFinalizeFailed;
    }
    return TextId::MsgWriteFailed;
}
}

int OpSnapshot::count(ItemState wanted) const {
    int total = 0;
    for (const auto& item : items)
        if (item.state == wanted) ++total;
    return total;
}

Coordinator::~Coordinator() {
    cancel = true;
    if (worker.joinable()) worker.join();
}

bool Coordinator::busy() const {
    std::lock_guard<std::mutex> lock(mutex);
    return state.active;
}

OpSnapshot Coordinator::snapshot() const {
    std::lock_guard<std::mutex> lock(mutex);
    return state;
}

void Coordinator::dismiss() {
    std::lock_guard<std::mutex> lock(mutex);
    if (state.active) return;
    const std::uint64_t serial = state.serial;
    state = OpSnapshot{};
    state.serial = serial;
}

void Coordinator::requestCancel() {
    std::lock_guard<std::mutex> lock(mutex);
    if (!state.active || !state.cancellable) return;
    state.cancelRequested = true;
    cancel = true;
}

template <typename Fn>
bool Coordinator::launch(OpKind kind, bool cancellable, std::vector<OpItem> items, Fn work) {
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (state.active) return false;
    }
    if (worker.joinable()) worker.join();
    {
        std::lock_guard<std::mutex> lock(mutex);
        const std::uint64_t serial = state.serial;
        state = OpSnapshot{};
        state.serial = serial;
        state.kind = kind;
        state.active = true;
        state.cancellable = cancellable;
        state.items = std::move(items);
    }
    cancel = false;
    appLog("operation: launching kind=%d with %zu items, cancellable=%d", static_cast<int>(kind), state.items.size(),
           cancellable ? 1 : 0);
    worker = std::thread([work] {
        appLogSetThreadName("worker");
        work();
    });
    return true;
}

void Coordinator::setItem(int index, ItemState itemState, TextId message, const std::string& detail) {
    std::lock_guard<std::mutex> lock(mutex);
    if (index < 0 || index >= static_cast<int>(state.items.size())) return;
    state.items[static_cast<std::size_t>(index)].state = itemState;
    state.items[static_cast<std::size_t>(index)].message = message;
    state.items[static_cast<std::size_t>(index)].detail = detail;
    if (itemState == ItemState::Running) state.currentItem = index;
}

void Coordinator::finish() {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto& item : state.items) {
        if (item.state == ItemState::Queued || item.state == ItemState::Running) {
            item.state = ItemState::Skipped;
            item.message = state.cancelled ? TextId::MsgCancelled : TextId::MsgNotStarted;
        }
    }
    state.active = false;
    state.finished = true;
    state.speedKnown = false;
    state.etaKnown = false;
    ++state.serial;
    appLog("operation %d finished: done=%d skipped=%d failed=%d", static_cast<int>(state.kind),
           state.count(ItemState::Done), state.count(ItemState::Skipped), state.count(ItemState::Failed));
}

// ---------------------------------------------------------------- Backup ---

bool Coordinator::startBackup(std::vector<GameEntry> games, std::string usbRoot, int usbIndex) {
    std::vector<OpItem> items;
    for (const auto& game : games) items.push_back({game.name + "  " + game.titleId});
    return launch(OpKind::Backup, true, std::move(items), [this, games = std::move(games), usbRoot, usbIndex] {
        runBackup(games, usbRoot, usbIndex);
        finish();
    });
}

void Coordinator::runBackup(const std::vector<GameEntry>& games, const std::string& usbRoot, int usbIndex) {
    platform::JailbreakScope privileged;
    appLog("backup: %zu games to %s", games.size(), usbRoot.c_str());
    std::vector<std::vector<CopyJob>> plans;
    std::uint64_t total = 0;
    for (const auto& game : games) {
        plans.push_back(planBackup(game, usbRoot));
        total += bytesToCopy(plans.back());
    }
    const fs::Capacity capacity = fs::capacity(usbRoot);
    constexpr std::uint64_t Margin = 16ull * 1024 * 1024;
    if (!capacity.known || capacity.freeBytes < total + Margin) {
        const std::string detail = format("{0} / {1}", {fs::formatBytes(total), fs::formatBytes(capacity.freeBytes)});
        for (std::size_t i = 0; i < games.size(); ++i)
            setItem(static_cast<int>(i), ItemState::Failed, TextId::MsgDiskFull, detail);
        return;
    }
    {
        std::lock_guard<std::mutex> lock(mutex);
        state.bytesKnown = true;
        state.bytesTotal = total;
    }

    std::uint64_t completed = 0;
    RateMeter meter;
    meter.reset(0);
    bool abortQueue = false;
    for (std::size_t g = 0; g < games.size() && !abortQueue; ++g) {
        const auto& game = games[g];
        const int item = static_cast<int>(g);
        setItem(item, ItemState::Running, TextId::MsgCopying);
        int copied = 0;
        int existed = 0;
        int failedAddOns = 0;
        bool failed = false;
        TextId failure = TextId::MsgWriteFailed;
        std::string failureDetail;
        for (const auto& job : plans[g]) {
            if (cancel) break;
            {
                std::lock_guard<std::mutex> lock(mutex);
                state.game = game.name;
                state.package = job.label;
                state.status = TextId::MsgCopying;
                state.statusDetail.clear();
            }
            const std::uint64_t base = completed;
            const unsigned long long jobStarted = appLogMillis();
            ProgressLog progressLog;
            appLog("backup: start %s: %s -> %s (%llu bytes, kind %d)", job.label.c_str(), job.source.c_str(),
                   job.destination.c_str(), static_cast<unsigned long long>(job.size), static_cast<int>(job.kind));
            std::string detail;
            const CopyResult result = copyPackage(job, [&](std::uint64_t bytes) {
                meter.sample(base + bytes);
                if (progressLog.due())
                    appLog("backup: %s copied=%llu of %llu, queue %llu of %llu, speed=%.0f B/s", job.label.c_str(),
                           static_cast<unsigned long long>(bytes), static_cast<unsigned long long>(job.size),
                           static_cast<unsigned long long>(base + bytes), static_cast<unsigned long long>(total), meter.value());
                std::lock_guard<std::mutex> lock(mutex);
                state.bytesDone = base + bytes;
                state.percentKnown = state.bytesTotal > 0;
                state.percent = state.bytesTotal ? static_cast<int>(state.bytesDone * 100 / state.bytesTotal) : 0;
                state.speedKnown = meter.known();
                state.bytesPerSecond = meter.value();
                state.etaKnown = meter.known() && state.bytesTotal >= state.bytesDone;
                if (state.etaKnown)
                    state.etaSeconds = static_cast<std::uint64_t>((state.bytesTotal - state.bytesDone) / meter.value());
                return !cancel.load();
            }, detail);
            appLog("backup %s %s: result %d %s", game.titleId.c_str(), job.label.c_str(), static_cast<int>(result), detail.c_str());
            appLog("backup: %s finished in %llu ms (%s -> %s, %llu bytes)", job.label.c_str(), appLogMillis() - jobStarted,
                   job.source.c_str(), job.destination.c_str(), static_cast<unsigned long long>(job.size));

            if (result == CopyResult::Copied) {
                completed += job.size;
                ++copied;
                continue;
            }
            if (result == CopyResult::Exists) {
                ++existed;
                continue;
            }
            if (result == CopyResult::Cancelled) break;

            TextId message = copyMessage(result);
            if ((result == CopyResult::WriteFailed || result == CopyResult::FinalizeFailed ||
                 result == CopyResult::Incomplete) && !platform::usbMounted(usbIndex)) {
                message = TextId::MsgUsbRemoved;
            }
            if (message == TextId::MsgUsbRemoved || message == TextId::MsgDiskFull) abortQueue = true;
            if (job.kind == CopyKind::AddOn && !abortQueue) {
                ++failedAddOns;
                if (!failed) {
                    failure = message;
                    failureDetail = job.label + (detail.empty() ? "" : ": " + detail);
                }
                continue;
            }
            failed = true;
            failure = message;
            failureDetail = job.label + (detail.empty() ? "" : ": " + detail);
            break;  // Itemzflow also stops a title when its base or update copy fails.
        }

        if (cancel) {
            std::lock_guard<std::mutex> lock(mutex);
            state.cancelled = true;
            state.items[g].state = ItemState::Skipped;
            state.items[g].message = TextId::MsgCancelled;
            break;
        }
        if (failed) {
            setItem(item, ItemState::Failed, failure, failureDetail);
        } else if (failedAddOns > 0) {
            // Itemzflow reports overall success even when an add-on copy fails; this does not.
            appLog("backup %s: %d add-ons failed, first: %s", game.titleId.c_str(), failedAddOns, failureDetail.c_str());
            setItem(item, ItemState::Failed, TextId::MsgAddOnsFailed, std::to_string(failedAddOns));
        } else if (copied == 0 && existed > 0) {
            setItem(item, ItemState::Skipped, TextId::MsgExists);
        } else {
            setItem(item, ItemState::Done, TextId::MsgCopied,
                    existed > 0 ? format("{0} + {1}", {std::to_string(copied), std::to_string(existed)}) : std::string{});
        }
    }
}

// ------------------------------------------------------------------ Dump ---

bool Coordinator::startDump(DumpRequest request) {
    std::vector<OpItem> items{{request.title + "  " + request.titleId}};
    return launch(OpKind::Dump, false, std::move(items), [this, request = std::move(request)] {
        runDump(request);
        finish();
    });
}

void Coordinator::runDump(const DumpRequest& request) {
    platform::JailbreakScope privileged;
    setItem(0, ItemState::Running, TextId::MsgDumpRunning);
    {
        std::lock_guard<std::mutex> lock(mutex);
        state.game = request.title;
        state.package = request.outputRoot;
        state.status = TextId::MsgDumpRunning;
    }
    const DumpOutcome outcome = ::runDump(request, [this](int percent, const std::string& message) {
        appLog("dump: progress %d%%: %s", percent, message.c_str());
        std::string line = message;
        const auto newline = line.find_last_of('\n');
        if (newline != std::string::npos) line = line.substr(newline + 1);
        std::lock_guard<std::mutex> lock(mutex);
        state.percentKnown = percent >= 0 && percent <= 100;
        state.percent = percent;
        state.statusDetail = line;
    });
    switch (outcome) {
        case DumpOutcome::Done: setItem(0, ItemState::Done, TextId::MsgDumpDone, request.outputRoot); break;
        case DumpOutcome::NotRunning: setItem(0, ItemState::Failed, TextId::MsgGameNotRunning); break;
        case DumpOutcome::OutputExists: setItem(0, ItemState::Failed, TextId::MsgDumpExists); break;
        case DumpOutcome::Failed: setItem(0, ItemState::Failed, TextId::MsgDumpFailed); break;
        case DumpOutcome::Unavailable: setItem(0, ItemState::Failed, TextId::MsgPs4Only); break;
    }
}

// --------------------------------------------------------- Install/Restore ---

bool Coordinator::startInstall(std::vector<InstallRequest> packages, OpKind kind, std::string title) {
    std::vector<OpItem> items;
    for (const auto& package : packages) items.push_back({package.label});
    return launch(kind, true, std::move(items), [this, packages = std::move(packages), title = std::move(title)] {
        {
            std::lock_guard<std::mutex> lock(mutex);
            state.game = title;
        }
        runInstall(packages);
        finish();
    });
}

void Coordinator::runInstall(const std::vector<InstallRequest>& packages) {
    platform::JailbreakScope privileged;
    InstallService service;
    for (std::size_t i = 0; i < packages.size(); ++i) {
        if (cancel) {
            std::lock_guard<std::mutex> lock(mutex);
            state.cancelled = true;
            break;
        }
        const auto& request = packages[i];
        const int item = static_cast<int>(i);
        PkgInfo info;
        std::string error;
        if (!readPkgInfo(request.path, info, error)) {
            setItem(item, ItemState::Failed, TextId::MsgBadPkg, error);
            continue;
        }
        setItem(item, ItemState::Running, TextId::MsgRegistering);
        RateMeter meter;
        ProgressLog progressLog;
        appLog("install: start %s kind=%s title_id=%s title='%s' size=%llu", request.path.c_str(), pkgKindName(info.kind),
               info.titleId.c_str(), info.title.c_str(), static_cast<unsigned long long>(info.fileSize));
        meter.reset(0);
        {
            std::lock_guard<std::mutex> lock(mutex);
            state.package = fs::baseName(request.path);
            state.status = TextId::MsgRegistering;
            state.statusDetail.clear();
            state.bytesKnown = state.percentKnown = state.speedKnown = state.etaKnown = false;
        }
        std::uint32_t code = 0;
        const InstallOutcome outcome = service.install(request.path, info.title.empty() ? info.titleId : info.title,
            info.kind == PkgKind::App, info.kind == PkgKind::Patch || info.kind == PkgKind::AddOn,
            [&](const InstallProgress& progress) {
                meter.sample(progress.transferred);
                if (progressLog.due())
                    appLog("install: %s transferred=%llu length=%llu (%llu%%) speed=%.0f B/s", request.path.c_str(),
                           static_cast<unsigned long long>(progress.transferred), static_cast<unsigned long long>(progress.length),
                           progress.length ? static_cast<unsigned long long>(progress.transferred * 100 / progress.length) : 0ULL,
                           meter.value());
                std::lock_guard<std::mutex> lock(mutex);
                state.status = TextId::MsgInstalling;
                state.items[i].message = TextId::MsgInstalling;
                state.bytesKnown = progress.length > 0;
                state.bytesDone = progress.transferred;
                state.bytesTotal = progress.length;
                state.percentKnown = progress.length > 0;
                state.percent = progress.length ? static_cast<int>(progress.transferred * 100 / progress.length) : 0;
                state.speedKnown = meter.known();
                state.bytesPerSecond = meter.value();
                state.etaKnown = meter.known() && progress.length >= progress.transferred;
                if (state.etaKnown)
                    state.etaSeconds = static_cast<std::uint64_t>((progress.length - progress.transferred) / meter.value());
            }, code);
        appLog("install %s: outcome %d code 0x%08X", request.path.c_str(), static_cast<int>(outcome), code);
        switch (outcome) {
            case InstallOutcome::Installed: setItem(item, ItemState::Done, TextId::MsgInstalled); break;
            case InstallOutcome::AlreadyInstalled: setItem(item, ItemState::Skipped, TextId::MsgAlreadyInstalled); break;
            case InstallOutcome::BaseMissing: setItem(item, ItemState::Failed, TextId::MsgBaseMissing); break;
            case InstallOutcome::Busy: setItem(item, ItemState::Failed, TextId::MsgInstallBusy); break;
            case InstallOutcome::Failed: setItem(item, ItemState::Failed, TextId::MsgInstallError, hex(code)); break;
            case InstallOutcome::Stalled: setItem(item, ItemState::Failed, TextId::MsgInstallStalled); break;
            case InstallOutcome::Unavailable:
                setItem(item, ItemState::Failed, TextId::MsgInstallerUnavailable, code ? hex(code) : "PS4");
                return;  // the service will not start for the remaining packages either
        }
    }
}
