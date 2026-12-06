#pragma once

#include "catalog.h"
#include "dump_adapter.h"
#include "i18n.h"
#include "operations.h"
#include "pkgmeta.h"
#include "restore.h"
#include "settings.h"
#include "storage.h"

#include <map>
#include <set>
#include <string>
#include <vector>

enum class Page { Home, Backup, Restore, Installer, Settings, Info };

enum class Action {
    Up, Down, Left, Right, Confirm, Back, Toggle, Options, Help, PreviousSection, NextSection, Quit
};

enum class MenuCommand {
    BackupMarked, BackupFocused, DumpMenu, MarkAll, ClearMarks, Rescan, Help, Exit, CancelOperation,
    InstallMarked, InstallFocused, RestoreGame,
    DumpAll, DumpBase, DumpPatch, DumpAddOns, DumpRemaster
};

struct MenuItem {
    TextId label;
    MenuCommand command;
};

struct Menu {
    bool open = false;
    std::vector<MenuItem> items;
    int focus = 0;
};

enum class DialogKind { None, Info, ConfirmBackup, ConfirmDump, ConfirmLaunch, ConfirmInstall, ConfirmRestore, ConfirmCancel };

struct Dialog {
    DialogKind kind = DialogKind::None;
    std::string title;
    std::string body;
    int focus = 0; // 0 = continue, 1 = cancel
    // Payloads
    std::vector<GameEntry> games;
    int usbIndex = -1;
    std::string usbRoot;
    DumpRequest dump;
    std::vector<InstallRequest> installs;
    OpKind installKind = OpKind::Install;
    std::string installTitle;
};

struct BrowserEntry {
    std::string name;
    std::string path;
    bool directory = false;
    std::uint64_t size = 0;
};

struct PkgMetaCache {
    bool ok = false;
    PkgInfo info;
    std::string error;
};

struct Browser {
    int device = -1;            // -1: list of USB devices
    std::string path;
    std::vector<BrowserEntry> entries;
    int focus = 0;
    std::set<std::string> marked;
    std::map<std::string, PkgMetaCache> meta;
};

struct AppState {
    Page page = Page::Home;
    int focus = 0;
    bool homeButtons = false; // Home: focus moved from the tiles down to Start / Information
    int homeButton = 0;       // 0 = Start, 1 = Information
    int infoSection = 0;      // Info page: 0 Backup, 1 Restore, 2 Install PKG, 3 Settings
    int infoScroll = 0;       // Info page scroll offset in pixels (clamped by the UI)
    bool running = true;
    bool showHelp = false;
    bool controllerConnected = false;
    bool crossConfirms = true;  // resolved from settings and the system assignment
    int systemConfirm = -1;
    Settings settings;
    bool settingsDirty = false;

    bool consoleAccess = true;
    std::string consoleAccessError;

    CatalogSnapshot catalog;
    bool catalogLoading = false;  // first scan runs off the main thread
    StorageSnapshot storage;
    RestoreScan restore;
    bool restoreScanned = false;
    int restoreFocus = 0;
    Browser browser;

    Menu menu;
    Dialog dialog;
    OpSnapshot op;
    bool redraw = true;  // set by anything that changes what is on screen
    std::uint64_t handledSerial = 0;
};

void dispatch(AppState& state, Coordinator& coordinator, Action action);
// Applies settings that affect input, after loading or changing them.
void applySettings(AppState& state);
void refreshStorage(AppState& state);
// Installs a new USB inventory and fixes up anything that pointed at a removed device.
void applyStorage(AppState& state, StorageSnapshot storage);
void refreshBrowser(AppState& state);
void rescanRestore(AppState& state);
const PkgMetaCache& browserMeta(AppState& state, const std::string& path);
const UsbDevice* backupDestination(const AppState& state);
