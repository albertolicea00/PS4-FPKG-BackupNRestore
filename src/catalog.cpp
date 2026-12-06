#include "catalog.h"

#include "fs.h"
#include "log.h"
#include "pkgmeta.h"
#include "platform.h"
#include "sfo.h"

#include <algorithm>
#include <array>

// Installed-title discovery. Paths and lookups follow Itemzflow
// (GLES2_itemzflow.cpp rescan_for_apps, ls_dir.cpp index_items_from_dir,
// utils.cpp does_patch_exist/count_dlc and is_fpkg), with /mnt/ext1 added
// everywhere Itemzflow's backup path omitted it.
namespace {
constexpr std::array<const char*, 3> AppRoots = {"/user/app", "/mnt/ext0/user/app", "/mnt/ext1/user/app"};
constexpr std::array<const char*, 3> PatchRoots = {"/user/patch", "/mnt/ext1/user/patch", "/mnt/ext0/user/patch"};
constexpr std::array<const char*, 4> AddonRoots = {
    "/user/addcont", "/mnt/ext0/user/addcont", "/mnt/ext1/user/addcont", "/mnt/disc/addcont"};

bool isTitleId(const std::string& value) {
    if (value.size() != 9) return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    });
}

std::string firstFile(std::initializer_list<std::string> candidates) {
    for (const auto& candidate : candidates) {
        const std::string mapped = platform::path(candidate);
        if (fs::isRegularFile(mapped)) return mapped;
    }
    return {};
}

void addDlc(GameEntry& game, const std::string& package, std::string name, std::string contentId) {
    const auto duplicate = std::find_if(game.dlc.begin(), game.dlc.end(),
        [&](const DlcEntry& entry) { return entry.packagePath == package; });
    if (duplicate != game.dlc.end()) return;
    DlcEntry entry;
    entry.packagePath = package;
    fs::fileSize(package, entry.size);
    if (name.empty() || contentId.empty()) {
        PkgInfo info;
        std::string error;
        if (readPkgInfo(package, info, error)) {
            if (name.empty()) name = info.title;
            if (contentId.empty()) contentId = info.contentId;
        }
    }
    entry.name = name.empty() ? fs::baseName(fs::parent(package)) : name;
    entry.contentId = contentId;
    appLog("catalog: %s add-on '%s' content=%s size=%llu path=%s", game.titleId.c_str(), entry.name.c_str(),
           entry.contentId.c_str(), static_cast<unsigned long long>(entry.size), entry.packagePath.c_str());
    game.dlc.push_back(std::move(entry));
}

void findDlc(GameEntry& game) {
    // Itemzflow resolves names and directories through addcont.db, then looks
    // for <addcont root>/<TitleID>/<dir_name>/ac.pkg.
    for (const auto& record : platform::dlcRecords(game.titleId)) {
        for (const char* root : AddonRoots) {
            const std::string package = platform::path(std::string(root) + "/" + game.titleId + "/" +
                                                       record.directory + "/ac.pkg");
            if (fs::isRegularFile(package)) {
                addDlc(game, package, record.title, record.contentId);
                break;
            }
        }
    }
    // When the database is unavailable, fall back to the add-on folders themselves.
    for (const char* root : AddonRoots) {
        const std::string directory = platform::path(std::string(root) + "/" + game.titleId);
        std::vector<fs::DirEntry> entries;
        if (!fs::list(directory, entries)) continue;
        for (const auto& entry : entries) {
            if (!entry.directory) continue;
            const std::string package = fs::join(fs::join(directory, entry.name), "ac.pkg");
            if (fs::isRegularFile(package)) addDlc(game, package, {}, {});
        }
    }
}

bool loadOne(const std::string& titleId, const std::string& root, GameEntry& out) {
    const std::string package = fs::join(fs::join(root, titleId), "app.pkg");
    if (!fs::isRegularFile(package)) return false;

    const std::string sfoPath = firstFile({
        "/system_data/priv/appmeta/" + titleId + "/param.sfo",
        "/system_data/priv/appmeta/external/" + titleId + "/param.sfo",
        "/user/app/" + titleId + "/sce_sys/param.sfo"
    });
    Sfo sfo;
    PkgInfo info;
    std::string error;
    const bool pkgReadable = readPkgInfo(package, info, error);
    if (!sfoPath.empty()) readSfoFile(sfoPath, sfo);

    out.titleId = titleId;
    out.name = sfo.valid() ? sfo.text("TITLE") : std::string{};
    if (out.name.empty() && sfo.valid()) out.name = sfo.text("TITLE_01");
    if (out.name.empty() && pkgReadable) out.name = info.title;
    if (out.name.empty()) out.name = titleId;
    out.version = sfo.valid() ? sfo.text("APP_VER") : std::string{};
    if (out.version.empty() && pkgReadable) out.version = info.appVersion;
    out.packagePath = package;
    fs::fileSize(package, out.baseSize);
    out.fpkgKnown = pkgReadable;
    out.fpkg = pkgReadable && info.fpkg;

    for (const char* patchRoot : PatchRoots) {
        const std::string patch = platform::path(std::string(patchRoot) + "/" + titleId + "/patch.pkg");
        if (!fs::isRegularFile(patch)) continue;
        out.patchPath = patch;
        fs::fileSize(patch, out.patchSize);
        PkgInfo patchInfo;
        if (readPkgInfo(patch, patchInfo, error)) out.patchVersion = patchInfo.appVersion;
        break;
    }
    out.iconPath = firstFile({
        "/user/appmeta/" + titleId + "/icon0.png",
        "/user/appmeta/external/" + titleId + "/icon0.png",
        "/system_data/priv/appmeta/" + titleId + "/icon0.png"
    });
    appLog("catalog: %s root=%s sfo=%s name='%s' version=%s pkg_ok=%d icon=%s patch=%s patch_ver=%s", titleId.c_str(),
           root.c_str(), sfoPath.empty() ? "(none)" : sfoPath.c_str(), out.name.c_str(), out.version.c_str(),
           pkgReadable ? 1 : 0, out.iconPath.empty() ? "(none)" : out.iconPath.c_str(),
           out.patchPath.empty() ? "(none)" : out.patchPath.c_str(), out.patchVersion.c_str());
    findDlc(out);
    return true;
}
}

std::uint64_t GameEntry::totalSize() const {
    std::uint64_t total = baseSize + patchSize;
    for (const auto& item : dlc) total += item.size;
    return total;
}

CatalogSnapshot scanInstalledGames() {
    CatalogSnapshot snapshot;
    platform::JailbreakScope privileged;
    const unsigned long long started = appLogMillis();
    appLog("catalog: scan start");
    platform::loadDlcDatabase();
    for (const char* rootValue : AppRoots) {
        const std::string root = platform::path(rootValue);
        std::vector<fs::DirEntry> entries;
        if (!fs::list(root, entries)) continue;
        snapshot.accessible = true;
        for (const auto& entry : entries) {
            if (!entry.directory || !isTitleId(entry.name)) continue;
            const bool known = std::any_of(snapshot.games.begin(), snapshot.games.end(),
                [&](const GameEntry& game) { return game.titleId == entry.name; });
            if (known) continue;
            GameEntry game;
            if (loadOne(entry.name, root, game)) snapshot.games.push_back(std::move(game));
        }
    }
    std::sort(snapshot.games.begin(), snapshot.games.end(),
        [](const GameEntry& left, const GameEntry& right) { return fs::lower(left.name) < fs::lower(right.name); });
    snapshot.status = snapshot.accessible ? "Installed-title scan complete" : "Unable to access installed-title paths";
    for (const auto& game : snapshot.games)
        appLog("catalog: %s base=%llu patch=%llu dlc=%zu fpkg=%d", game.titleId.c_str(),
               static_cast<unsigned long long>(game.baseSize), static_cast<unsigned long long>(game.patchSize),
               game.dlc.size(), game.fpkgKnown ? (game.fpkg ? 1 : 0) : -1);
    appLog("catalog: %zu titles, accessible=%d, took %llu ms", snapshot.games.size(), snapshot.accessible ? 1 : 0,
           appLogMillis() - started);
    return snapshot;
}
