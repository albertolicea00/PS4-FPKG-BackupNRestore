#pragma once

#include <cstdint>
#include <functional>
#include <string>

// Local PKG installation through the PS4 BGFT service, adapted from Itemzflow
// itemzflow/source/installpkg.cpp (pkginstall, install_prog, bgft_init/fini).
// Differences: never uninstalls an existing title, cleans up the services on
// every path, paces progress polling, guards division by zero and only reports
// success after BGFT reports the whole package transferred without an error.
enum class InstallOutcome {
    Installed,
    AlreadyInstalled, // title/version present; nothing was changed
    BaseMissing,      // update or add-on whose base game is not installed
    Busy,             // the system is already installing this content
    Failed,
    Unavailable,      // PS4 services missing (or desktop build)
    Stalled
};

struct InstallProgress {
    bool started = false;       // task registered and started
    std::uint64_t transferred = 0;
    std::uint64_t length = 0;
};

class InstallService {
public:
    InstallService();
    ~InstallService();
    InstallService(const InstallService&) = delete;
    InstallService& operator=(const InstallService&) = delete;

    // Blocks until the package reaches a terminal state. progress is called
    // from the calling thread roughly four times per second.
    InstallOutcome install(const std::string& path, const std::string& displayName, bool isApp, bool isPatchOrAddOn,
                           const std::function<void(const InstallProgress&)>& progress,
                           std::uint32_t& errorCode);

private:
    bool ready(std::uint32_t& errorCode);
    void shutdown();
    bool appInst = false;
    bool bgft = false;
    void* heap = nullptr;
};
