#pragma once

#include <string>
#include <vector>

// Console integration boundary. Every PS4 system call the app makes outside the
// installer and dumper adapters goes through here, so the desktop build can
// substitute a simulated filesystem (FPKG_SIM_ROOT) for development and tests.
namespace platform {

constexpr int UsbSlots = 8;

// Loads Itemzflow's jailbreak PRX so the app can read installed titles and
// write to USB. Returns false and fills error when it is unavailable.
bool init(std::string& error);
void shutdown();
// Leaves through the system launcher (PS4); the clean way to close the app.
void exitToSystem();

// Escalated credentials only while an instance exists (nestable, any thread).
// Everything that reads console paths or USB storage runs inside one.
class JailbreakScope {
public:
    JailbreakScope();
    ~JailbreakScope();
    JailbreakScope(const JailbreakScope&) = delete;
    JailbreakScope& operator=(const JailbreakScope&) = delete;
};
void enterPrivileged();
void leavePrivileged();
bool jailbroken();

// Maps an absolute console path. On PS4 this is the identity; on desktop it
// prefixes FPKG_SIM_ROOT when that variable is set.
std::string path(const std::string& consolePath);

// True when the console reports /mnt/usb<index> as a mounted mass-storage device.
bool usbMounted(int index, bool verbose = false);

// System Cross/Circle assignment: 1 = Cross confirms, 0 = Circle confirms, -1 = unknown.
int systemConfirmButton();
// Writes firmware, user, process and path-access details to the log.
void logSystemInfo();

struct DlcRecord {
    std::string directory;   // addcont directory name
    std::string title;       // display name from the system database
    std::string contentId;
};
// Reads the system add-on database once (see platform.cpp for the open strategy).
void loadDlcDatabase();
// Records loaded by loadDlcDatabase() for one title. Empty when unavailable.
std::vector<DlcRecord> dlcRecords(const std::string& titleId);

// Starts an installed title through the launcher service. Returns 0 on success
// or the system error code.
unsigned int launchTitle(const std::string& titleId);
// True when titleId is the running foreground/background game.
bool titleIsRunning(const std::string& titleId);

// Native installer queries. Return false when the service is unavailable.
bool appExists(const std::string& titleId, bool& exists);

} // namespace platform
