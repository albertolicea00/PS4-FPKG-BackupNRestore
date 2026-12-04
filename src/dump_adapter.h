#pragma once

#include <functional>
#include <string>

// Game dumping through Itemzflow's libdumper. A dump extracts the game's files
// from the running title's mounted image; it is not an installable PKG.
enum class DumpMode { All, Base, Patch, Remaster, AddOns };

struct DumpRequest {
    std::string titleId;
    std::string title;
    std::string outputRoot;   // e.g. /mnt/usb0/dumps
    DumpMode mode = DumpMode::All;
    bool hasPatch = false;
    bool hasAddOns = false;
};

enum class DumpOutcome { Done, NotRunning, OutputExists, Failed, Unavailable };

// True when the title's app0 image is mounted, i.e. the game is running.
bool gameImageMounted(const std::string& titleId);
// Folder names libdumper will create for this request (used to refuse overwriting).
bool dumpOutputExists(const DumpRequest& request);
// progress(percent, message) receives libdumper's own progress reports.
DumpOutcome runDump(const DumpRequest& request, const std::function<void(int, const std::string&)>& progress);
