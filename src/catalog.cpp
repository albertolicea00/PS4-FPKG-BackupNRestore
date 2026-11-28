#include "catalog.h"

#include "log.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#ifdef PS4_BUILD
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#define log_debug(...) appLog(__VA_ARGS__)
#include "upstream/itemzflow_sfo.hpp"
#undef log_debug

namespace {
constexpr std::uint32_t SfoMagic = 0x46535000;
constexpr std::uint32_t PkgMagic = 0x544e437f;
constexpr std::uint32_t FpkgFlag = 0x00000001;
constexpr const char* AppRoots[] = {
    "/user/app",
    "/mnt/ext0/user/app",
    "/mnt/ext1/user/app"
};

bool isDirectory(const std::string& path) {
    struct stat info{};
    return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
}

bool isRegularFile(const std::string& path) {
    struct stat info{};
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

bool isTitleId(const std::string& value) {
    if (value.size() != 9) return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    });
}

bool validSfo(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() < sizeof(SfoHeader)) return false;

    SfoHeader header{};
    std::memcpy(&header, bytes.data(), sizeof(header));
    if (header.magic != SfoMagic) return false;

    const std::uint64_t entriesStart = sizeof(SfoHeader);
    const std::uint64_t entriesEnd = entriesStart +
        static_cast<std::uint64_t>(header.entryCount) * sizeof(SfoEntry);
    if (entriesEnd > bytes.size() || header.keyTabOffs < entriesEnd ||
        header.keyTabOffs >= header.dataTabOffs || header.dataTabOffs > bytes.size())
        return false;

    for (std::uint32_t i = 0; i < header.entryCount; ++i) {
        SfoEntry entry{};
        std::memcpy(&entry, bytes.data() + entriesStart + i * sizeof(SfoEntry), sizeof(entry));
        const std::uint64_t keyStart = static_cast<std::uint64_t>(header.keyTabOffs) + entry.keyOffs;
        const std::uint64_t dataStart = static_cast<std::uint64_t>(header.dataTabOffs) + entry.dataOffs;
        const std::uint64_t dataEnd = dataStart + entry.paramLen;
        if (keyStart >= header.dataTabOffs || dataStart > bytes.size() || dataEnd > bytes.size())
            return false;
        const auto* key = reinterpret_cast<const char*>(bytes.data() + keyStart);
        const auto keyBytes = header.dataTabOffs - keyStart;
        if (!std::memchr(key, '\0', static_cast<std::size_t>(keyBytes))) return false;

        if ((entry.paramFmt == Fmt_StrS || entry.paramFmt == Fmt_Utf8) &&
            (entry.paramLen == 0 || !std::memchr(bytes.data() + dataStart, '\0', entry.paramLen)))
            return false;
    }
    return true;
}

bool readFile(const std::string& path, std::vector<std::uint8_t>& bytes) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    file.seekg(0, std::ios::end);
    const auto length = file.tellg();
    if (length <= 0 || static_cast<std::uint64_t>(length) > 4 * 1024 * 1024) return false;
    file.seekg(0, std::ios::beg);
    bytes.resize(static_cast<std::size_t>(length));
    file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return file.good() || (file.eof() && static_cast<std::size_t>(file.gcount()) == bytes.size());
}

std::string firstExisting(const std::array<std::string, 3>& paths) {
    for (const auto& path : paths) {
        if (isRegularFile(path)) return path;
    }
    return {};
}

bool identifyFpkg(const std::string& path, bool& fpkg) {
    const int fd = open(path.c_str(), O_RDONLY);
    if (fd < 0) return false;
    std::uint32_t header[2]{};
    const ssize_t count = read(fd, header, sizeof(header));
    const int closeResult = close(fd);
    if (count != sizeof(header) || closeResult != 0 || header[0] != PkgMagic) return false;
    fpkg = (header[1] & FpkgFlag) == 0;
    return true;
}

bool loadOne(const std::string& titleId, const std::string& root, GameEntry& out) {
    const std::string package = root + "/" + titleId + "/app.pkg";
    if (!isRegularFile(package)) return false;

    const std::string sfoPath = firstExisting({{
        "/system_data/priv/appmeta/" + titleId + "/param.sfo",
        "/system_data/priv/appmeta/external/" + titleId + "/param.sfo",
        "/user/app/" + titleId + "/sce_sys/param.sfo"
    }});
    if (sfoPath.empty()) return false;

    std::vector<std::uint8_t> bytes;
    if (!readFile(sfoPath, bytes) || !validSfo(bytes)) return false;

    SfoReader sfo(bytes);
    out.titleId = titleId;
    out.name = sfo.GetValueFor<std::string>("TITLE");
    if (out.name.empty()) out.name = sfo.GetValueFor<std::string>("TITLE_01");
    if (out.name.empty()) out.name = titleId;
    out.version = sfo.GetValueFor<std::string>("APP_VER");
    if (out.version.empty()) out.version = sfo.GetValueFor<std::string>("VERSION");
    out.packagePath = package;
    out.patchPath = firstExisting({{
        "/user/patch/" + titleId + "/patch.pkg",
        "/mnt/ext1/user/patch/" + titleId + "/patch.pkg",
        "/mnt/ext0/user/patch/" + titleId + "/patch.pkg"
    }});
    out.iconPath = firstExisting({{
        "/user/appmeta/" + titleId + "/icon0.png",
        "/user/appmeta/external/" + titleId + "/icon0.png",
        "/user/appmeta/ITEM00001/icon0.png"
    }});
    out.fpkgKnown = identifyFpkg(package, out.fpkg);
    return true;
}
}
#endif

CatalogSnapshot scanInstalledGames() {
    CatalogSnapshot snapshot;
#ifdef PS4_BUILD
    bool scannedRoot = false;
    for (const char* rootValue : AppRoots) {
        const std::string root(rootValue);
        DIR* directory = opendir(root.c_str());
        if (!directory) continue;
        scannedRoot = true;

        while (dirent* entry = readdir(directory)) {
            const std::string titleId(entry->d_name);
            if (!isTitleId(titleId)) continue;
            if (!isDirectory(root + "/" + titleId)) continue;

            GameEntry game;
            if (loadOne(titleId, root, game)) {
                const auto existing = std::find_if(snapshot.games.begin(), snapshot.games.end(),
                    [&](const GameEntry& candidate) { return candidate.titleId == titleId; });
                if (existing == snapshot.games.end()) snapshot.games.push_back(std::move(game));
            }
        }
        closedir(directory);
    }
    std::sort(snapshot.games.begin(), snapshot.games.end(),
        [](const GameEntry& left, const GameEntry& right) { return left.name < right.name; });
    snapshot.status = scannedRoot ? "Installed-title scan complete" : "Unable to access installed-title paths";
#else
    snapshot.status = "Installed-title discovery is available in the PS4 build";
#endif
    return snapshot;
}
