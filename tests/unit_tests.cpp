// Host tests for the platform-independent logic. Run with `make test`.
#include "backup.h"
#include "catalog.h"
#include "fs.h"
#include "i18n.h"
#include "pkgmeta.h"
#include "restore.h"
#include "settings.h"
#include "storage.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include <vector>

namespace {
int failures = 0;
int checks = 0;

#define CHECK(condition) do { ++checks; if (!(condition)) { ++failures; \
    std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); } } while (0)

void put32le(std::vector<std::uint8_t>& b, std::size_t at, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) b[at + i] = static_cast<std::uint8_t>(v >> (8 * i));
}
void put16le(std::vector<std::uint8_t>& b, std::size_t at, std::uint16_t v) {
    b[at] = static_cast<std::uint8_t>(v); b[at + 1] = static_cast<std::uint8_t>(v >> 8);
}
void put32be(std::vector<std::uint8_t>& b, std::size_t at, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) b[at + i] = static_cast<std::uint8_t>(v >> (24 - 8 * i));
}

std::vector<std::uint8_t> makeSfo(const std::vector<std::pair<std::string, std::string>>& strings) {
    const std::size_t count = strings.size();
    std::string keys;
    std::vector<std::uint16_t> keyOffsets;
    for (const auto& entry : strings) {
        keyOffsets.push_back(static_cast<std::uint16_t>(keys.size()));
        keys += entry.first;
        keys.push_back('\0');
    }
    while (keys.size() % 4) keys.push_back('\0');
    const std::size_t keyTab = 20 + 16 * count;
    const std::size_t dataTab = keyTab + keys.size();
    std::vector<std::uint8_t> data;
    std::vector<std::uint32_t> dataOffsets;
    for (const auto& entry : strings) {
        dataOffsets.push_back(static_cast<std::uint32_t>(data.size()));
        for (char c : entry.second) data.push_back(static_cast<std::uint8_t>(c));
        data.push_back(0);
        while (data.size() % 4) data.push_back(0);
    }
    std::vector<std::uint8_t> sfo(dataTab + data.size(), 0);
    put32le(sfo, 0, 0x46535000);
    put32le(sfo, 4, 0x101);
    put32le(sfo, 8, static_cast<std::uint32_t>(keyTab));
    put32le(sfo, 12, static_cast<std::uint32_t>(dataTab));
    put32le(sfo, 16, static_cast<std::uint32_t>(count));
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t e = 20 + 16 * i;
        put16le(sfo, e, keyOffsets[i]);
        put16le(sfo, e + 2, 0x204);
        put32le(sfo, e + 4, static_cast<std::uint32_t>(strings[i].second.size() + 1));
        put32le(sfo, e + 8, static_cast<std::uint32_t>(strings[i].second.size() + 1));
        put32le(sfo, e + 12, dataOffsets[i]);
    }
    std::memcpy(sfo.data() + keyTab, keys.data(), keys.size());
    std::memcpy(sfo.data() + dataTab, data.data(), data.size());
    return sfo;
}

// Writes a minimal PKG: header, one-entry table pointing at param.sfo, padding.
void writePkg(const std::string& path, const std::string& contentId, const std::string& category,
              const std::string& title, const std::string& version, bool fpkg = true,
              std::uint32_t contentFlags = 0, std::size_t padding = 0) {
    const auto sfo = makeSfo({{"APP_VER", version}, {"CATEGORY", category}, {"TITLE", title},
                              {"TITLE_ID", contentId.substr(7, 9)}});
    std::vector<std::uint8_t> pkg(0x2000 + sfo.size() + padding, 0);
    put32be(pkg, 0, 0x7F434E54);
    put32le(pkg, 4, fpkg ? 0x80000000u : 0x80000001u);
    put32be(pkg, 0x10, 1);
    put32be(pkg, 0x18, 0x1000);
    std::memcpy(pkg.data() + 0x40, contentId.data(), std::min<std::size_t>(36, contentId.size()));
    put32be(pkg, 0x78, contentFlags);
    // entry: id 0x1000, offset 0x2000, size
    put32be(pkg, 0x1000, 0x1000);
    put32be(pkg, 0x1000 + 16, 0x2000);
    put32be(pkg, 0x1000 + 20, static_cast<std::uint32_t>(sfo.size()));
    std::memcpy(pkg.data() + 0x2000, sfo.data(), sfo.size());
    fs::makeDirectories(fs::parent(path));
    std::FILE* file = std::fopen(path.c_str(), "wb");
    std::fwrite(pkg.data(), 1, pkg.size(), file);
    std::fclose(file);
}

void writeFile(const std::string& path, const std::string& content) {
    fs::makeDirectories(fs::parent(path));
    std::FILE* file = std::fopen(path.c_str(), "wb");
    std::fwrite(content.data(), 1, content.size(), file);
    std::fclose(file);
}

std::string readFile(const std::string& path) {
    std::string out;
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (!file) return out;
    char buffer[4096];
    std::size_t got;
    while ((got = std::fread(buffer, 1, sizeof(buffer), file)) > 0) out.append(buffer, got);
    std::fclose(file);
    return out;
}

void testFormatAndVersions() {
    CHECK(format("{0} of {1}", {"a", "b"}) == "a of b");
    CHECK(format("{1}{0}{2}", {"x", "y"}) == "yx");
    CHECK(std::string(tr(Language::Spanish, TextId::Back)) == "Atrás");
    CHECK(std::string(tr(Language::English, TextId::CopyToUsb)) == "Copy to USB");
    CHECK(compareVersions("01.05", "01.10") < 0);
    CHECK(compareVersions("02.00", "01.99") > 0);
    CHECK(compareVersions("1.0", "01.00") == 0);
    CHECK(fs::formatBytes(1536) == "1.5 KB");
    CHECK(sanitizeFileName("Pack: A/B?") == "Pack_ A_B_");
}

void testPkgMeta(const std::string& root) {
    const std::string path = root + "/base.pkg";
    writePkg(path, "UP0000-CUSA12345_00-GAMEBASE00000000", "gd", "Test Game", "01.00");
    PkgInfo info;
    std::string error;
    CHECK(readPkgInfo(path, info, error));
    CHECK(info.titleId == "CUSA12345");
    CHECK(info.kind == PkgKind::App);
    CHECK(info.title == "Test Game");
    CHECK(info.appVersion == "01.00");
    CHECK(info.fpkg);

    writePkg(root + "/retail.pkg", "UP0000-CUSA12345_00-GAMEBASE00000000", "gd", "Test Game", "01.00", false);
    CHECK(readPkgInfo(root + "/retail.pkg", info, error));
    CHECK(!info.fpkg);

    // Regression: real packages carry values at 0x430 larger than the file; they must still be accepted.
    {
        std::FILE* file = std::fopen(path.c_str(), "r+b");
        std::fseek(file, 0x430, SEEK_SET);
        const unsigned char huge[8] = {0, 0, 0, 0x10, 0, 0, 0, 0};
        std::fwrite(huge, 1, sizeof(huge), file);
        std::fclose(file);
        CHECK(readPkgInfo(path, info, error));
    }

    writeFile(root + "/notpkg.pkg", std::string(0x3000, 'x'));
    CHECK(!readPkgInfo(root + "/notpkg.pkg", info, error));
    writeFile(root + "/short.pkg", "\x7F" "CNT");
    CHECK(!readPkgInfo(root + "/short.pkg", info, error));
}

void testRestorePlan(const std::string& root) {
    const std::string usb = root + "/mnt/usb0";
    fs::makeDirectories(usb + "/CUSA12345");
    fs::makeDirectories(usb + "/loose");
    writePkg(usb + "/CUSA12345/CUSA12345_base.pkg", "UP0000-CUSA12345_00-GAMEBASE00000000", "gd", "Test Game", "01.00");
    writePkg(usb + "/CUSA12345/CUSA12345_patch.pkg", "UP0000-CUSA12345_00-GAMEBASE00000000", "gp", "Test Game", "01.05");
    writePkg(usb + "/loose/old-update.pkg", "UP0000-CUSA12345_00-GAMEBASE00000000", "gp", "Test Game", "01.02");
    writePkg(usb + "/CUSA12345/Bonus Pack.pkg", "UP0000-CUSA12345_00-BONUSPACK0000000", "ac", "Bonus Pack", "01.00");
    writePkg(usb + "/CUSA99999_patch.pkg", "EP0000-CUSA99999_00-OTHERGAME0000000", "gp", "Other", "01.01");
    writeFile(usb + "/CUSA12345/broken.pkg", "nope");
    fs::makeDirectories(usb + "/dumps/CUSA12345");
    writePkg(usb + "/dumps/CUSA12345/ignored.pkg", "UP0000-CUSA12345_00-GAMEBASE00000000", "gd", "Dump", "09.00");

    StorageSnapshot storage;
    UsbDevice device;
    device.index = 0;
    device.root = usb;
    storage.devices.push_back(device);
    const RestoreScan scan = scanBackups(storage);
    CHECK(scan.groups.size() == 2);
    CHECK(scan.unreadable.size() == 1);
    const BackupGroup* game = nullptr;
    const BackupGroup* other = nullptr;
    for (const auto& group : scan.groups) {
        if (group.titleId == "CUSA12345") game = &group;
        if (group.titleId == "CUSA99999") other = &group;
    }
    CHECK(game && other);
    if (game) {
        CHECK(game->hasBase);
        CHECK(game->plan.size() == 3);
        if (game->plan.size() == 3) {
            CHECK(game->plan[0].kind == PkgKind::App);
            CHECK(game->plan[1].kind == PkgKind::Patch);
            CHECK(game->plan[1].appVersion == "01.05");
            CHECK(game->plan[2].kind == PkgKind::AddOn);
        }
        CHECK(game->notes.size() == 1 && game->notes[0].kind == NoteKind::OlderPatch);
        CHECK(game->title == "Test Game");
    }
    if (other) {
        CHECK(!other->hasBase);
        CHECK(other->plan.size() == 1);
    }
}

void testCopy(const std::string& root) {
    const std::string source = root + "/src/app.pkg";
    std::string payload(9 * 1024 * 1024 + 17, '\0');
    for (std::size_t i = 0; i < payload.size(); ++i) payload[i] = static_cast<char>(i * 31);
    writeFile(source, payload);
    CopyJob job{CopyKind::Base, "CUSA00001_base.pkg", source, root + "/usb/CUSA00001/CUSA00001_base.pkg", payload.size()};

    std::string detail;
    std::uint64_t last = 0;
    CHECK(copyPackage(job, [&](std::uint64_t bytes) { last = bytes; return true; }, detail) == CopyResult::Copied);
    CHECK(last == payload.size());
    CHECK(readFile(job.destination) == payload);
    CHECK(!fs::exists(job.destination + ".part"));

    // Never overwrite.
    writeFile(job.destination, "existing");
    CHECK(copyPackage(job, nullptr, detail) == CopyResult::Exists);
    CHECK(readFile(job.destination) == "existing");
    CHECK(bytesToCopy({job}) == 0);

    // Cancellation discards the partial file.
    CopyJob second = job;
    second.destination = root + "/usb/CUSA00001/cancel.pkg";
    CHECK(copyPackage(second, [](std::uint64_t) { return false; }, detail) == CopyResult::Cancelled);
    CHECK(!fs::exists(second.destination));
    CHECK(!fs::exists(second.destination + ".part"));

    // A stale .part from an interrupted run is replaced.
    writeFile(second.destination + ".part", "stale");
    CHECK(copyPackage(second, nullptr, detail) == CopyResult::Copied);
    CHECK(readFile(second.destination) == payload);

    CopyJob missing = job;
    missing.source = root + "/src/none.pkg";
    missing.destination = root + "/usb/CUSA00001/none.pkg";
    CHECK(copyPackage(missing, nullptr, detail) == CopyResult::SourceMissing);
}

void testCatalogAndPlan(const std::string& root) {
    setenv("FPKG_SIM_ROOT", root.c_str(), 1);
    writePkg(root + "/user/app/CUSA11111/app.pkg", "UP0000-CUSA11111_00-GAMEBASE00000000", "gd", "Alpha", "01.00", true, 0, 1000);
    fs::makeDirectories(root + "/system_data/priv/appmeta/CUSA11111");
    const auto sfo = makeSfo({{"APP_VER", "01.00"}, {"CATEGORY", "gd"}, {"TITLE", "Alpha Game"}});
    writeFile(root + "/system_data/priv/appmeta/CUSA11111/param.sfo", std::string(sfo.begin(), sfo.end()));
    writePkg(root + "/user/patch/CUSA11111/patch.pkg", "UP0000-CUSA11111_00-GAMEBASE00000000", "gp", "Alpha", "01.07");
    writePkg(root + "/mnt/ext1/user/addcont/CUSA11111/DLC1/ac.pkg", "UP0000-CUSA11111_00-DLCPACK100000000", "ac", "Map/Pack", "01.00");
    fs::makeDirectories(root + "/user/app/NOTATITLE");

    const CatalogSnapshot catalog = scanInstalledGames();
    CHECK(catalog.accessible);
    CHECK(catalog.games.size() == 1);
    if (catalog.games.size() == 1) {
        const GameEntry& game = catalog.games[0];
        CHECK(game.name == "Alpha Game");
        CHECK(game.fpkgKnown && game.fpkg);
        CHECK(game.patchVersion == "01.07");
        CHECK(game.dlc.size() == 1);
        CHECK(game.totalSize() > game.baseSize);
        const auto jobs = planBackup(game, "/mnt/usb0");
        CHECK(jobs.size() == 3);
        if (jobs.size() == 3) {
            CHECK(jobs[0].destination == "/mnt/usb0/CUSA11111/CUSA11111_base.pkg");
            CHECK(jobs[1].destination == "/mnt/usb0/CUSA11111/CUSA11111_patch.pkg");
            CHECK(jobs[2].destination == "/mnt/usb0/CUSA11111/Map_Pack.pkg");
        }
    }
    unsetenv("FPKG_SIM_ROOT");
}

void testSettings(const std::string& root) {
    setenv("FPKG_DATA_DIR", (root + "/data").c_str(), 1);
    Settings settings;
    settings.language = Language::German;
    settings.confirm = ConfirmMode::Circle;
    settings.showSafeArea = true;
    settings.destinationUsb = 2;
    CHECK(saveSettings(settings));
    const Settings loaded = loadSettings();
    CHECK(loaded.language == Language::German);
    CHECK(loaded.confirm == ConfirmMode::Circle);
    CHECK(loaded.showSafeArea);
    CHECK(loaded.destinationUsb == 2);
    unsetenv("FPKG_DATA_DIR");
}
}

int main() {
    char pattern[] = "/tmp/fpkg-tests-XXXXXX";
    const char* root = mkdtemp(pattern);
    if (!root) return 2;
    testFormatAndVersions();
    testPkgMeta(root);
    testRestorePlan(root);
    testCopy(root);
    testCatalogAndPlan(root);
    testSettings(root);
    std::printf("%d checks, %d failures (scratch: %s)\n", checks, failures, root);
    return failures == 0 ? 0 : 1;
}
