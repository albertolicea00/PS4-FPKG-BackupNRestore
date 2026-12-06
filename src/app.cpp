#include "app.h"

#include "backup.h"
#include "fs.h"
#include "log.h"
#include "platform.h"

#include <algorithm>

namespace {
constexpr int SectionCount = 4;
constexpr int SettingCount = 5;

Page pageForSection(int section) {
    switch (section) {
        case 0: return Page::Backup;
        case 1: return Page::Restore;
        case 2: return Page::Installer;
        default: return Page::Settings;
    }
}

int sectionForPage(Page page) {
    switch (page) {
        case Page::Backup: return 0;
        case Page::Restore: return 1;
        case Page::Installer: return 2;
        case Page::Settings: return 3;
        case Page::Home: return 0;
        case Page::Info: return 0;
    }
    return 0;
}

Language& lang(AppState& state) { return state.settings.language; }

const char* actionName(Action action) {
    switch (action) {
        case Action::Up: return "Up";
        case Action::Down: return "Down";
        case Action::Left: return "Left";
        case Action::Right: return "Right";
        case Action::Confirm: return "Confirm";
        case Action::Back: return "Back";
        case Action::Toggle: return "Toggle";
        case Action::Options: return "Options";
        case Action::Help: return "Help";
        case Action::PreviousSection: return "PreviousSection";
        case Action::NextSection: return "NextSection";
        case Action::Quit: return "Quit";
    }
    return "?";
}

const char* pageName(Page page) {
    switch (page) {
        case Page::Home: return "Home";
        case Page::Backup: return "Backup";
        case Page::Restore: return "Restore";
        case Page::Installer: return "Installer";
        case Page::Settings: return "Settings";
        case Page::Info: return "Info";
    }
    return "?";
}

const char* dialogName(DialogKind kind) {
    switch (kind) {
        case DialogKind::None: return "None";
        case DialogKind::Info: return "Info";
        case DialogKind::ConfirmBackup: return "ConfirmBackup";
        case DialogKind::ConfirmDump: return "ConfirmDump";
        case DialogKind::ConfirmLaunch: return "ConfirmLaunch";
        case DialogKind::ConfirmInstall: return "ConfirmInstall";
        case DialogKind::ConfirmRestore: return "ConfirmRestore";
        case DialogKind::ConfirmCancel: return "ConfirmCancel";
    }
    return "?";
}

const char* menuName(MenuCommand command) {
    switch (command) {
        case MenuCommand::BackupMarked: return "BackupMarked";
        case MenuCommand::BackupFocused: return "BackupFocused";
        case MenuCommand::DumpMenu: return "DumpMenu";
        case MenuCommand::MarkAll: return "MarkAll";
        case MenuCommand::ClearMarks: return "ClearMarks";
        case MenuCommand::Rescan: return "Rescan";
        case MenuCommand::Help: return "Help";
        case MenuCommand::Exit: return "Exit";
        case MenuCommand::CancelOperation: return "CancelOperation";
        case MenuCommand::InstallMarked: return "InstallMarked";
        case MenuCommand::InstallFocused: return "InstallFocused";
        case MenuCommand::RestoreGame: return "RestoreGame";
        case MenuCommand::DumpAll: return "DumpAll";
        case MenuCommand::DumpBase: return "DumpBase";
        case MenuCommand::DumpPatch: return "DumpPatch";
        case MenuCommand::DumpAddOns: return "DumpAddOns";
        case MenuCommand::DumpRemaster: return "DumpRemaster";
    }
    return "?";
}

void info(AppState& state, const std::string& title, const std::string& body) {
    state.dialog = Dialog{};
    state.dialog.kind = DialogKind::Info;
    state.dialog.title = title;
    state.dialog.body = body;
    appLog("ui: info dialog '%s': %s", title.c_str(), body.c_str());
}

void ask(AppState& state, DialogKind kind, const std::string& title, const std::string& body) {
    state.dialog.kind = kind;
    state.dialog.title = title;
    state.dialog.body = body;
    state.dialog.focus = 0;
    appLog("ui: confirm dialog %s '%s': %s", dialogName(kind), title.c_str(), body.c_str());
}

void openMenu(AppState& state, std::vector<MenuItem> items) {
    state.menu.open = !items.empty();
    state.menu.items = std::move(items);
    state.menu.focus = 0;
    std::string names;
    for (const auto& item : state.menu.items) names += std::string(menuName(item.command)) + " ";
    appLog("ui: menu opened on %s: %s", pageName(state.page), names.c_str());
}

void moveFocus(int& focus, int count, int delta) {
    if (count <= 0) {
        focus = 0;
        return;
    }
    focus = std::clamp(focus + delta, 0, count - 1);
}

void enterPage(AppState& state, Page page) {
    appLog("ui: enter page %s (from %s)", pageName(page), pageName(state.page));
    const Page previous = state.page;
    state.page = page;
    state.focus = 0;
    if (page == Page::Home) {
        // Come back to the tile of the section just left; from the Info page,
        // keep the focus on the Information button.
        state.focus = previous == Page::Info ? state.infoSection : sectionForPage(previous);
        state.homeButtons = previous == Page::Info;
        state.homeButton = previous == Page::Info ? 1 : 0;
    }
    if (page == Page::Restore && !state.restoreScanned) rescanRestore(state);
    if (page == Page::Installer) refreshBrowser(state);
}

// ------------------------------------------------------------ Backup ---

std::vector<GameEntry> markedGames(const AppState& state) {
    std::vector<GameEntry> games;
    for (const auto& game : state.catalog.games)
        if (game.selected) games.push_back(game);
    return games;
}

void requestBackup(AppState& state, std::vector<GameEntry> games) {
    platform::JailbreakScope privileged;
    const Language language = state.settings.language;
    if (games.empty()) {
        info(state, tr(language, TextId::PageBackupTitle), tr(language, TextId::DlgNothingSelected));
        return;
    }
    const UsbDevice* destination = backupDestination(state);
    if (!destination) {
        info(state, tr(language, TextId::NoDestination), tr(language, TextId::DlgNoDestination));
        return;
    }
    std::uint64_t needed = 0;
    for (const auto& game : games) needed += bytesToCopy(planBackup(game, destination->root));
    const fs::Capacity capacity = fs::capacity(destination->root);
    appLog("backup: request %zu games, %llu bytes still to copy, destination usb%d %s, capacity known=%d free=%llu",
           games.size(), static_cast<unsigned long long>(needed), destination->index, destination->root.c_str(),
           capacity.known ? 1 : 0, static_cast<unsigned long long>(capacity.freeBytes));
    for (const auto& game : games) appLog("backup:   %s '%s' total=%llu", game.titleId.c_str(), game.name.c_str(),
                                          static_cast<unsigned long long>(game.totalSize()));
    if (!capacity.known || capacity.freeBytes < needed + 16ull * 1024 * 1024) {
        info(state, tr(language, TextId::MsgDiskFull),
             format(tr(language, TextId::DlgNoSpace), {fs::formatBytes(needed), fs::formatBytes(capacity.freeBytes)}));
        return;
    }
    state.dialog = Dialog{};
    state.dialog.games = std::move(games);
    state.dialog.usbIndex = destination->index;
    state.dialog.usbRoot = destination->root;
    ask(state, DialogKind::ConfirmBackup,
        format(tr(language, TextId::DlgBackupTitle), {std::to_string(state.dialog.games.size())}),
        format(tr(language, TextId::DlgBackupBody), {fs::formatBytes(needed), std::to_string(destination->index)}));
}

void requestDump(AppState& state, DumpMode mode) {
    platform::JailbreakScope privileged;
    appLog("dump: request mode=%d focus=%d", static_cast<int>(mode), state.focus);
    const Language language = state.settings.language;
    if (state.catalog.games.empty()) return;
    const GameEntry& game = state.catalog.games[static_cast<std::size_t>(state.focus)];
#ifndef PS4_BUILD
    info(state, tr(language, TextId::MenuDump), tr(language, TextId::DlgPs4Only));
    (void)mode;
    (void)game;
    return;
#else
    const UsbDevice* destination = backupDestination(state);
    if (!destination) {
        info(state, tr(language, TextId::NoDestination), tr(language, TextId::DlgNoDestination));
        return;
    }
    DumpRequest request;
    request.titleId = game.titleId;
    request.title = game.name;
    request.outputRoot = fs::join(destination->root, "dumps");
    request.mode = mode;
    request.hasPatch = !game.patchPath.empty();
    request.hasAddOns = !game.dlc.empty();
    state.dialog = Dialog{};
    state.dialog.dump = request;
    if (!gameImageMounted(game.titleId)) {
        ask(state, DialogKind::ConfirmLaunch, tr(language, TextId::DlgLaunchTitle),
            format(tr(language, TextId::DlgLaunchBody), {game.name}));
        return;
    }
    if (dumpOutputExists(request)) {
        info(state, tr(language, TextId::MsgDumpExists), tr(language, TextId::DlgDumpExists));
        return;
    }
    ask(state, DialogKind::ConfirmDump, format(tr(language, TextId::DlgDumpTitle), {game.name}),
        format(tr(language, TextId::DlgDumpBody), {request.outputRoot}));
#endif
}

// ------------------------------------------------------- Install / Restore ---

void requestInstall(AppState& state, std::vector<std::string> paths) {
    appLog("install: request for %zu packages", paths.size());
    for (const auto& path : paths) appLog("install:   %s", path.c_str());
    const Language language = state.settings.language;
    if (paths.empty()) {
        info(state, tr(language, TextId::PageInstallerTitle), tr(language, TextId::DlgNothingSelected));
        return;
    }
    state.dialog = Dialog{};
    std::uint64_t bytes = 0;
    for (const auto& path : paths) {
        const PkgMetaCache& meta = browserMeta(state, path);
        InstallRequest request;
        request.path = path;
        request.label = fs::baseName(path);
        request.kind = meta.ok ? meta.info.kind : PkgKind::Other;
        bytes += meta.ok ? meta.info.fileSize : 0;
        state.dialog.installs.push_back(request);
    }
    state.dialog.installKind = OpKind::Install;
    state.dialog.installTitle = tr(language, TextId::PageInstallerTitle);
    ask(state, DialogKind::ConfirmInstall,
        format(tr(language, TextId::DlgInstallTitle), {std::to_string(paths.size())}),
        format(tr(language, TextId::DlgInstallBody), {fs::formatBytes(bytes)}));
}

void requestRestore(AppState& state) {
    appLog("restore: request for focus %d of %zu groups", state.restoreFocus, state.restore.groups.size());
    const Language language = state.settings.language;
    if (state.restore.groups.empty()) return;
    const BackupGroup& group = state.restore.groups[static_cast<std::size_t>(state.restoreFocus)];
    if (group.plan.empty()) {
        info(state, group.title, tr(language, TextId::RestoreNoBase));
        return;
    }
    state.dialog = Dialog{};
    for (const auto& package : group.plan) {
        InstallRequest request;
        request.path = package.path;
        request.label = std::string(pkgKindName(package.kind)) + "  " + fs::baseName(package.path);
        request.kind = package.kind;
        state.dialog.installs.push_back(request);
    }
    state.dialog.installKind = OpKind::Restore;
    state.dialog.installTitle = group.title;
    ask(state, DialogKind::ConfirmRestore, format(tr(language, TextId::DlgRestoreTitle), {group.title}),
        format(tr(language, TextId::DlgRestoreBody), {std::to_string(group.plan.size()), fs::formatBytes(group.planBytes)}));
}

std::vector<std::string> markedPackages(const AppState& state) {
    return {state.browser.marked.begin(), state.browser.marked.end()};
}

const BrowserEntry* focusedEntry(const AppState& state) {
    const auto& browser = state.browser;
    if (browser.device < 0 || browser.entries.empty()) return nullptr;
    if (browser.focus < 0 || browser.focus >= static_cast<int>(browser.entries.size())) return nullptr;
    return &browser.entries[static_cast<std::size_t>(browser.focus)];
}

std::string deviceRoot(const AppState& state, int index) {
    const UsbDevice* device = state.storage.find(index);
    return device ? device->root : std::string{};
}

void browserUp(AppState& state) {
    appLog("browser: up from device=%d path=%s", state.browser.device, state.browser.path.c_str());
    Browser& browser = state.browser;
    if (browser.device < 0) {
        enterPage(state, Page::Home);
        return;
    }
    const std::string root = deviceRoot(state, browser.device);
    if (browser.path == root || root.empty()) {
        const int device = browser.device;
        browser.device = -1;
        browser.path.clear();
        refreshBrowser(state);
        for (std::size_t i = 0; i < state.storage.devices.size(); ++i)
            if (state.storage.devices[i].index == device) browser.focus = static_cast<int>(i);
        return;
    }
    const std::string previous = browser.path;
    browser.path = fs::parent(browser.path);
    refreshBrowser(state);
    for (std::size_t i = 0; i < browser.entries.size(); ++i)
        if (browser.entries[i].path == previous) browser.focus = static_cast<int>(i);
}

void browserConfirm(AppState& state) {
    appLog("browser: confirm device=%d path=%s focus=%d", state.browser.device, state.browser.path.c_str(), state.browser.focus);
    Browser& browser = state.browser;
    if (browser.device < 0) {
        if (state.storage.devices.empty()) return;
        const UsbDevice& device = state.storage.devices[static_cast<std::size_t>(browser.focus)];
        browser.device = device.index;
        browser.path = device.root;
        refreshBrowser(state);
        return;
    }
    const BrowserEntry* entry = focusedEntry(state);
    if (!entry) return;
    if (entry->directory) {
        if (entry->name == "..") {
            browserUp(state);
        } else {
            browser.path = entry->path;
            refreshBrowser(state);
        }
        return;
    }
    std::vector<std::string> paths = markedPackages(state);
    if (paths.empty()) paths.push_back(entry->path);
    requestInstall(state, std::move(paths));
}

// --------------------------------------------------------------- Menus ---

void openPageMenu(AppState& state) {
    std::vector<MenuItem> items;
    switch (state.page) {
        case Page::Backup:
            if (!state.catalog.games.empty()) {
                const bool anyMarked = std::any_of(state.catalog.games.begin(), state.catalog.games.end(),
                    [](const GameEntry& game) { return game.selected; });
                if (anyMarked) items.push_back({TextId::MenuBackupSelected, MenuCommand::BackupMarked});
                items.push_back({TextId::MenuBackupFocused, MenuCommand::BackupFocused});
                items.push_back({TextId::MenuDump, MenuCommand::DumpMenu});
                items.push_back({TextId::MenuSelectAll, MenuCommand::MarkAll});
                if (anyMarked) items.push_back({TextId::MenuClearSelection, MenuCommand::ClearMarks});
            }
            items.push_back({TextId::MenuRescan, MenuCommand::Rescan});
            break;
        case Page::Restore:
            if (!state.restore.groups.empty()) items.push_back({TextId::MenuRestoreGame, MenuCommand::RestoreGame});
            items.push_back({TextId::MenuRescan, MenuCommand::Rescan});
            break;
        case Page::Installer: {
            const BrowserEntry* entry = focusedEntry(state);
            if (!state.browser.marked.empty()) items.push_back({TextId::MenuInstallSelected, MenuCommand::InstallMarked});
            if (entry && !entry->directory) items.push_back({TextId::MenuInstallFocused, MenuCommand::InstallFocused});
            if (state.browser.device >= 0) items.push_back({TextId::MenuSelectAll, MenuCommand::MarkAll});
            if (!state.browser.marked.empty()) items.push_back({TextId::MenuClearSelection, MenuCommand::ClearMarks});
            items.push_back({TextId::MenuRescan, MenuCommand::Rescan});
            break;
        }
        case Page::Home:
        case Page::Settings:
        case Page::Info:
            break;
    }
    items.push_back({TextId::MenuHelp, MenuCommand::Help});
    items.push_back({TextId::MenuExit, MenuCommand::Exit});
    openMenu(state, std::move(items));
}

void runMenu(AppState& state, Coordinator& coordinator, MenuCommand command) {
    appLog("ui: menu command %s on %s", menuName(command), pageName(state.page));
    state.menu.open = false;
    switch (command) {
        case MenuCommand::BackupMarked: requestBackup(state, markedGames(state)); break;
        case MenuCommand::BackupFocused:
            if (!state.catalog.games.empty())
                requestBackup(state, {state.catalog.games[static_cast<std::size_t>(state.focus)]});
            break;
        case MenuCommand::DumpMenu: {
            if (state.catalog.games.empty()) break;
            const GameEntry& game = state.catalog.games[static_cast<std::size_t>(state.focus)];
            std::vector<MenuItem> items{{TextId::DumpAll, MenuCommand::DumpAll}, {TextId::DumpBase, MenuCommand::DumpBase}};
            if (!game.patchPath.empty()) items.push_back({TextId::DumpPatch, MenuCommand::DumpPatch});
            if (!game.dlc.empty()) items.push_back({TextId::DumpAddOns, MenuCommand::DumpAddOns});
            items.push_back({TextId::DumpRemaster, MenuCommand::DumpRemaster});
            openMenu(state, std::move(items));
            break;
        }
        case MenuCommand::MarkAll:
            if (state.page == Page::Backup) {
                for (auto& game : state.catalog.games) game.selected = true;
            } else if (state.page == Page::Installer) {
                for (const auto& entry : state.browser.entries)
                    if (!entry.directory) state.browser.marked.insert(entry.path);
            }
            break;
        case MenuCommand::ClearMarks:
            if (state.page == Page::Backup) {
                for (auto& game : state.catalog.games) game.selected = false;
            } else {
                state.browser.marked.clear();
            }
            break;
        case MenuCommand::Rescan:
            refreshStorage(state);
            if (state.page == Page::Backup && !state.catalogLoading) {
                state.catalog = scanInstalledGames();
                state.focus = 0;
            } else if (state.page == Page::Restore) {
                rescanRestore(state);
            } else if (state.page == Page::Installer) {
                refreshBrowser(state);
            }
            break;
        case MenuCommand::Help: state.showHelp = true; break;
        case MenuCommand::Exit:
            // Leaving from inside the app rejails and exits through the launcher,
            // the safe alternative to closing from the system menu.
            appLog("ui: exit requested from the menu");
            state.running = false;
            break;
        case MenuCommand::CancelOperation: {
            const Language language = state.settings.language;
            const bool copy = state.op.kind == OpKind::Backup;
            ask(state, DialogKind::ConfirmCancel, tr(language, TextId::DlgCancelTitle),
                tr(language, copy ? TextId::DlgCancelCopy : TextId::DlgCancelInstall));
            break;
        }
        case MenuCommand::InstallMarked: requestInstall(state, markedPackages(state)); break;
        case MenuCommand::InstallFocused:
            if (const BrowserEntry* entry = focusedEntry(state)) requestInstall(state, {entry->path});
            break;
        case MenuCommand::RestoreGame: requestRestore(state); break;
        case MenuCommand::DumpAll: requestDump(state, DumpMode::All); break;
        case MenuCommand::DumpBase: requestDump(state, DumpMode::Base); break;
        case MenuCommand::DumpPatch: requestDump(state, DumpMode::Patch); break;
        case MenuCommand::DumpAddOns: requestDump(state, DumpMode::AddOns); break;
        case MenuCommand::DumpRemaster: requestDump(state, DumpMode::Remaster); break;
    }
    (void)coordinator;
}

// -------------------------------------------------------------- Dialogs ---

void acceptDialog(AppState& state, Coordinator& coordinator) {
    appLog("ui: dialog %s accepted", dialogName(state.dialog.kind));
    Dialog dialog = std::move(state.dialog);
    state.dialog = Dialog{};
    const Language language = state.settings.language;
    bool started = true;
    switch (dialog.kind) {
        case DialogKind::ConfirmBackup:
            started = coordinator.startBackup(std::move(dialog.games), dialog.usbRoot, dialog.usbIndex);
            break;
        case DialogKind::ConfirmDump:
            started = coordinator.startDump(dialog.dump);
            break;
        case DialogKind::ConfirmLaunch: {
            const unsigned int error = [&] {
                platform::JailbreakScope privileged;
                return platform::launchTitle(dialog.dump.titleId);
            }();
            if (error != 0) {
                char code[16];
                std::snprintf(code, sizeof(code), "0x%08X", error);
                info(state, tr(language, TextId::DlgLaunchTitle), format(tr(language, TextId::DlgLaunchFailed), {code}));
            }
            break;
        }
        case DialogKind::ConfirmInstall:
        case DialogKind::ConfirmRestore:
            started = coordinator.startInstall(std::move(dialog.installs), dialog.installKind, dialog.installTitle);
            if (started) state.browser.marked.clear();
            break;
        case DialogKind::ConfirmCancel:
            coordinator.requestCancel();
            break;
        case DialogKind::Info:
        case DialogKind::None:
            break;
    }
    appLog("ui: dialog %s result: operation started=%d", dialogName(dialog.kind), started ? 1 : 0);
    if (!started) info(state, tr(language, TextId::DlgCancel), tr(language, TextId::DlgBusy));
}

void handleDialog(AppState& state, Coordinator& coordinator, Action action) {
    const bool single = state.dialog.kind == DialogKind::Info;
    switch (action) {
        case Action::Left: case Action::Up: if (!single) state.dialog.focus = 0; break;
        case Action::Right: case Action::Down: if (!single) state.dialog.focus = 1; break;
        case Action::Back:
            appLog("ui: dialog %s dismissed with Back", dialogName(state.dialog.kind));
            state.dialog = Dialog{};
            break;
        case Action::Confirm:
            if (single || state.dialog.focus == 1) {
                appLog("ui: dialog %s closed (%s)", dialogName(state.dialog.kind), single ? "ok" : "cancel");
                state.dialog = Dialog{};
            }
            else acceptDialog(state, coordinator);
            break;
        default: break;
    }
}

void toggleSetting(AppState& state, int direction) {
    Settings& settings = state.settings;
    switch (state.focus) {
        case 0: settings.showSafeArea = !settings.showSafeArea; break;
        case 1: settings.showButtonHints = !settings.showButtonHints; break;
        case 2: settings.confirm = static_cast<ConfirmMode>((static_cast<int>(settings.confirm) + direction + 3) % 3); break;
        case 3: {
            constexpr int count = static_cast<int>(Language::Count);
            lang(state) = static_cast<Language>((static_cast<int>(lang(state)) + direction + count) % count);
            break;
        }
        case 4: {
            // Cycle: automatic, then each connected USB.
            std::vector<int> options{-1};
            for (const auto& device : state.storage.devices) options.push_back(device.index);
            auto current = std::find(options.begin(), options.end(), settings.destinationUsb);
            int position = current == options.end() ? 0 : static_cast<int>(current - options.begin());
            position = (position + direction + static_cast<int>(options.size())) % static_cast<int>(options.size());
            settings.destinationUsb = options[static_cast<std::size_t>(position)];
            break;
        }
        default: return;
    }
    state.settingsDirty = true;
    appLog("settings: safe_area=%d hints=%d confirm=%d language=%s destination=%d (cross confirms=%d)",
           settings.showSafeArea ? 1 : 0, settings.showButtonHints ? 1 : 0, static_cast<int>(settings.confirm),
           languageName(settings.language), settings.destinationUsb, state.crossConfirms ? 1 : 0);
    applySettings(state);
}
}

void applySettings(AppState& state) {
    switch (state.settings.confirm) {
        case ConfirmMode::Cross: state.crossConfirms = true; break;
        case ConfirmMode::Circle: state.crossConfirms = false; break;
        case ConfirmMode::System: state.crossConfirms = state.systemConfirm != 0; break;
    }
}

void refreshStorage(AppState& state) {
    applyStorage(state, scanStorage());
}

void applyStorage(AppState& state, StorageSnapshot storage) {
    appLog("storage: applying inventory with %zu devices (mask 0x%02X)", storage.devices.size(), storage.mountMask);
    for (const auto& device : storage.devices)
        appLog("storage: usb%d root=%s writable=%d capacity_known=%d free=%llu total=%llu", device.index,
               device.root.c_str(), device.writable ? 1 : 0, device.capacity.known ? 1 : 0,
               static_cast<unsigned long long>(device.capacity.freeBytes),
               static_cast<unsigned long long>(device.capacity.totalBytes));
    state.storage = std::move(storage);
    state.redraw = true;
    if (state.browser.device >= 0 && !state.storage.find(state.browser.device)) {
        state.browser.device = -1;
        state.browser.path.clear();
    }
    if (state.page == Page::Installer) refreshBrowser(state);
}

void refreshBrowser(AppState& state) {
    platform::JailbreakScope privileged;
    appLog("browser: refresh device=%d path=%s", state.browser.device, state.browser.path.c_str());
    Browser& browser = state.browser;
    browser.entries.clear();
    if (browser.device < 0) {
        browser.focus = std::clamp(browser.focus, 0, std::max(0, static_cast<int>(state.storage.devices.size()) - 1));
        return;
    }
    std::vector<fs::DirEntry> items;
    if (!fs::list(browser.path, items)) {
        browser.device = -1;
        browser.path.clear();
        browser.focus = 0;
        return;
    }
    if (browser.path != deviceRoot(state, browser.device))
        browser.entries.push_back({"..", fs::parent(browser.path), true, 0});
    for (const auto& item : items) {
        if (item.directory) {
            if (!item.name.empty() && item.name[0] == '.') continue;
            browser.entries.push_back({item.name, fs::join(browser.path, item.name), true, 0});
        } else if (fs::hasSuffix(item.name, ".pkg")) {
            browser.entries.push_back({item.name, fs::join(browser.path, item.name), false, item.size});
        }
    }
    browser.focus = std::clamp(browser.focus, 0, std::max(0, static_cast<int>(browser.entries.size()) - 1));
}

void rescanRestore(AppState& state) {
    const unsigned long long started = appLogMillis();
    state.restore = scanBackups(state.storage);
    state.restoreScanned = true;
    state.restoreFocus = std::clamp(state.restoreFocus, 0, std::max(0, static_cast<int>(state.restore.groups.size()) - 1));
    appLog("restore: scan found %zu games, %zu unreadable, took %llu ms", state.restore.groups.size(),
           state.restore.unreadable.size(), appLogMillis() - started);
    for (const auto& group : state.restore.groups) {
        appLog("restore:   %s '%s' packages=%zu plan=%zu base=%d notes=%zu bytes=%llu", group.titleId.c_str(),
               group.title.c_str(), group.packages.size(), group.plan.size(), group.hasBase ? 1 : 0, group.notes.size(),
               static_cast<unsigned long long>(group.planBytes));
        for (const auto& step : group.plan)
            appLog("restore:     plan %s %s v%s", pkgKindName(step.kind), step.path.c_str(), step.appVersion.c_str());
    }
}

const PkgMetaCache& browserMeta(AppState& state, const std::string& path) {
    auto found = state.browser.meta.find(path);
    if (found != state.browser.meta.end()) return found->second;
    PkgMetaCache entry;
    platform::JailbreakScope privileged;
    entry.ok = readPkgInfo(path, entry.info, entry.error);
    return state.browser.meta.emplace(path, std::move(entry)).first->second;
}

const UsbDevice* backupDestination(const AppState& state) {
    return state.storage.destination(state.settings.destinationUsb);
}

void dispatch(AppState& state, Coordinator& coordinator, Action action) {
    appLog("input: %s on %s focus=%d restoreFocus=%d browserFocus=%d menu=%d dialog=%s op=%s", actionName(action),
           pageName(state.page), state.focus, state.restoreFocus, state.browser.focus, state.menu.open ? 1 : 0,
           dialogName(state.dialog.kind), state.op.active ? "active" : (state.op.finished ? "finished" : "idle"));
    state.redraw = true;
    if (action == Action::Quit) {
        state.running = false;
        return;
    }
    if (state.showHelp) {
        if (action == Action::Back || action == Action::Confirm || action == Action::Help || action == Action::Options)
            state.showHelp = false;
        return;
    }
    if (state.dialog.kind != DialogKind::None) {
        handleDialog(state, coordinator, action);
        return;
    }
    if (state.menu.open) {
        const int count = static_cast<int>(state.menu.items.size());
        if (action == Action::Up) state.menu.focus = (state.menu.focus + count - 1) % count;
        else if (action == Action::Down) state.menu.focus = (state.menu.focus + 1) % count;
        else if (action == Action::Back || action == Action::Options) state.menu.open = false;
        else if (action == Action::Confirm) runMenu(state, coordinator, state.menu.items[static_cast<std::size_t>(state.menu.focus)].command);
        return;
    }
    // An operation panel is modal: it can be cancelled (when safe) or dismissed once finished.
    if (state.op.active) {
        if (action == Action::Options) {
            std::vector<MenuItem> items;
            if (state.op.cancellable && !state.op.cancelRequested)
                items.push_back({TextId::MenuCancel, MenuCommand::CancelOperation});
            items.push_back({TextId::MenuHelp, MenuCommand::Help});
            openMenu(state, std::move(items));
        }
        return;
    }
    if (state.op.finished) {
        if (action == Action::Confirm || action == Action::Back) coordinator.dismiss();
        return;
    }

    if (action == Action::Help) {
        state.showHelp = true;
        return;
    }
    if (action == Action::Options) {
        openPageMenu(state);
        return;
    }
    if (action == Action::PreviousSection || action == Action::NextSection) {
        const int step = action == Action::NextSection ? 1 : -1;
        if (state.page == Page::Home) {
            state.focus = (state.focus + step + SectionCount) % SectionCount;
            state.homeButtons = false;
        } else if (state.page == Page::Info) {
            state.infoSection = (state.infoSection + step + SectionCount) % SectionCount;
            state.infoScroll = 0;
        } else {
            enterPage(state, pageForSection((sectionForPage(state.page) + step + SectionCount) % SectionCount));
        }
        return;
    }

    switch (state.page) {
        case Page::Home:
            if (!state.homeButtons) {
                // Tiles: choosing one moves the focus down to Start / Information.
                if (action == Action::Left) state.focus = (state.focus + SectionCount - 1) % SectionCount;
                else if (action == Action::Right) state.focus = (state.focus + 1) % SectionCount;
                else if (action == Action::Confirm || action == Action::Down) {
                    state.homeButtons = true;
                    state.homeButton = 0;
                }
            } else {
                if (action == Action::Left || action == Action::Right) state.homeButton = 1 - state.homeButton;
                else if (action == Action::Back || action == Action::Up) state.homeButtons = false;
                else if (action == Action::Confirm) {
                    if (state.homeButton == 0) {
                        enterPage(state, pageForSection(state.focus));
                    } else {
                        state.infoSection = state.focus;
                        state.infoScroll = 0;
                        enterPage(state, Page::Info);
                    }
                }
            }
            break;

        case Page::Info:
            if (action == Action::Down) state.infoScroll += 90;
            else if (action == Action::Up) state.infoScroll = std::max(0, state.infoScroll - 90);
            else if (action == Action::Right) state.infoScroll += 600;
            else if (action == Action::Left) state.infoScroll = std::max(0, state.infoScroll - 600);
            else if (action == Action::Back || action == Action::Confirm) enterPage(state, Page::Home);
            break;

        case Page::Settings:
            if (action == Action::Back) enterPage(state, Page::Home);
            else if (action == Action::Up) state.focus = (state.focus + SettingCount - 1) % SettingCount;
            else if (action == Action::Down) state.focus = (state.focus + 1) % SettingCount;
            else if (action == Action::Left) toggleSetting(state, -1);
            else if (action == Action::Right || action == Action::Confirm || action == Action::Toggle) toggleSetting(state, 1);
            break;

        case Page::Backup: {
            const int count = static_cast<int>(state.catalog.games.size());
            if (action == Action::Back) enterPage(state, Page::Home);
            else if (action == Action::Up) moveFocus(state.focus, count, -1);
            else if (action == Action::Down) moveFocus(state.focus, count, 1);
            else if (action == Action::Left) moveFocus(state.focus, count, -6);
            else if (action == Action::Right) moveFocus(state.focus, count, 6);
            else if (action == Action::Toggle && count > 0) {
                auto& game = state.catalog.games[static_cast<std::size_t>(state.focus)];
                game.selected = !game.selected;
            } else if (action == Action::Confirm && count > 0) {
                std::vector<GameEntry> games = markedGames(state);
                if (games.empty()) games.push_back(state.catalog.games[static_cast<std::size_t>(state.focus)]);
                requestBackup(state, std::move(games));
            }
            break;
        }

        case Page::Restore: {
            const int count = static_cast<int>(state.restore.groups.size());
            if (action == Action::Back) enterPage(state, Page::Home);
            else if (action == Action::Up) moveFocus(state.restoreFocus, count, -1);
            else if (action == Action::Down) moveFocus(state.restoreFocus, count, 1);
            else if (action == Action::Confirm && count > 0) requestRestore(state);
            break;
        }

        case Page::Installer: {
            Browser& browser = state.browser;
            const int count = browser.device < 0 ? static_cast<int>(state.storage.devices.size())
                                                 : static_cast<int>(browser.entries.size());
            if (action == Action::Back) browserUp(state);
            else if (action == Action::Up) moveFocus(browser.focus, count, -1);
            else if (action == Action::Down) moveFocus(browser.focus, count, 1);
            else if (action == Action::Left) moveFocus(browser.focus, count, -8);
            else if (action == Action::Right) moveFocus(browser.focus, count, 8);
            else if (action == Action::Confirm) browserConfirm(state);
            else if (action == Action::Toggle) {
                const BrowserEntry* entry = focusedEntry(state);
                if (entry && !entry->directory) {
                    if (!browser.marked.erase(entry->path)) browser.marked.insert(entry->path);
                }
            }
            break;
        }
    }
}
