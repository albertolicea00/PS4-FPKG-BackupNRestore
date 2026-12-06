#include "pkgmeta.h"

#include "fs.h"
#include "log.h"
#include "sfo.h"

#include <cstdio>
#include <cstring>
#include <vector>

namespace {
constexpr std::uint32_t PkgMagicBE = 0x7F434E54; // "\x7FCNT"
constexpr std::uint32_t SfoEntryId = 0x1000;
constexpr std::size_t HeaderBytes = 0x1000;
constexpr std::uint32_t MaxEntries = 0x10000;
constexpr std::uint32_t MaxSfoBytes = 4 * 1024 * 1024;

std::uint32_t be32(const std::uint8_t* p) {
    return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16) | (std::uint32_t(p[2]) << 8) | p[3];
}

std::uint64_t be64(const std::uint8_t* p) {
    return (std::uint64_t(be32(p)) << 32) | be32(p + 4);
}

bool readAt(std::FILE* file, std::uint64_t offset, void* buffer, std::size_t size) {
    if (std::fseek(file, static_cast<long>(offset), SEEK_SET) != 0) return false;
    return std::fread(buffer, 1, size, file) == size;
}

bool isTitleId(const std::string& value) {
    if (value.size() != 9) return false;
    for (const char c : value)
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return false;
    return true;
}

int number(const std::string& value, std::size_t& index) {
    int result = 0;
    while (index < value.size() && value[index] >= '0' && value[index] <= '9') {
        result = result * 10 + (value[index] - '0');
        ++index;
    }
    return result;
}
}

static bool readPkgInfoImpl(const std::string& path, PkgInfo& out, std::string& error) {
    out = PkgInfo{};
    out.path = path;
    if (!fs::fileSize(path, out.fileSize)) {
        error = "File cannot be read";
        return false;
    }
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (!file) {
        error = "File cannot be opened";
        return false;
    }
    std::vector<std::uint8_t> header(HeaderBytes);
    if (out.fileSize < HeaderBytes || !readAt(file, 0, header.data(), header.size())) {
        std::fclose(file);
        error = "File is too short to be a PKG";
        return false;
    }
    if (be32(header.data()) != PkgMagicBE) {
        std::fclose(file);
        error = "Not a PS4 PKG (bad magic)";
        return false;
    }

    // Same test as Itemzflow is_fpkg: the native-endian flags word at offset 4.
    std::uint32_t flags = 0;
    std::memcpy(&flags, header.data() + 4, sizeof(flags));
    out.fpkg = (flags & 0x00000001u) == 0;

    const std::uint32_t entryCount = be32(header.data() + 0x10);
    const std::uint32_t tableOffset = be32(header.data() + 0x18);
    char contentId[37]{};
    std::memcpy(contentId, header.data() + 0x40, 36);
    out.contentId = contentId;
    if (out.contentId.size() >= 16) out.titleId = out.contentId.substr(7, 9);
    if (!isTitleId(out.titleId)) out.titleId.clear();
    out.contentType = be32(header.data() + 0x74);
    out.contentFlags = be32(header.data() + 0x78);
    out.packageSize = be64(header.data() + 0x430);

    if (entryCount > 0 && entryCount <= MaxEntries &&
        static_cast<std::uint64_t>(tableOffset) + std::uint64_t(entryCount) * 32 <= out.fileSize) {
        std::vector<std::uint8_t> table(std::size_t(entryCount) * 32);
        if (readAt(file, tableOffset, table.data(), table.size())) {
            for (std::uint32_t i = 0; i < entryCount; ++i) {
                const std::uint8_t* entry = table.data() + std::size_t(i) * 32;
                if (be32(entry) != SfoEntryId) continue;
                const std::uint32_t offset = be32(entry + 16);
                const std::uint32_t size = be32(entry + 20);
                if (size == 0 || size > MaxSfoBytes || std::uint64_t(offset) + size > out.fileSize) break;
                std::vector<std::uint8_t> bytes(size);
                Sfo sfo;
                if (readAt(file, offset, bytes.data(), bytes.size()) && sfo.load(std::move(bytes))) {
                    out.hasSfo = true;
                    out.category = sfo.text("CATEGORY");
                    out.title = sfo.text("TITLE");
                    out.appVersion = sfo.text("APP_VER");
                    out.version = sfo.text("VERSION");
                    const std::string sfoTitleId = sfo.text("TITLE_ID");
                    if (out.titleId.empty() && isTitleId(sfoTitleId)) out.titleId = sfoTitleId;
                }
                break;
            }
        }
    }
    std::fclose(file);

    if (out.category == "gd") out.kind = PkgKind::App;
    else if (out.category == "gp") out.kind = PkgKind::Patch;
    else if (out.category == "ac") out.kind = PkgKind::AddOn;
    else out.kind = PkgKind::Other;

    // The 0x430 field (Itemzflow's pkg_header.package_size) is not a reliable
    // total size on real packages, so it is only logged; the native installer
    // validates the package itself.
    if (out.packageSize != 0 && out.fileSize < out.packageSize)
        appLog("pkg %s: header field 0x430=%llu, file=%llu (informational)", path.c_str(),
               static_cast<unsigned long long>(out.packageSize), static_cast<unsigned long long>(out.fileSize));
    if (out.titleId.empty()) {
        error = "PKG has no readable Title ID";
        return false;
    }
    return true;
}

const char* pkgKindName(PkgKind kind) {
    switch (kind) {
        case PkgKind::App: return "BASE";
        case PkgKind::Patch: return "PATCH";
        case PkgKind::AddOn: return "DLC";
        case PkgKind::Other: return "OTHER";
    }
    return "OTHER";
}

int compareVersions(const std::string& left, const std::string& right) {
    std::size_t a = 0;
    std::size_t b = 0;
    while (a < left.size() || b < right.size()) {
        const int x = number(left, a);
        const int y = number(right, b);
        if (x != y) return x < y ? -1 : 1;
        while (a < left.size() && (left[a] < '0' || left[a] > '9')) ++a;
        while (b < right.size() && (right[b] < '0' || right[b] > '9')) ++b;
    }
    return 0;
}

bool readPkgInfo(const std::string& path, PkgInfo& out, std::string& error) {
    const bool ok = readPkgInfoImpl(path, out, error);
    if (!ok) {
        appLog("pkg: %s rejected: %s (file=%llu bytes)", path.c_str(), error.c_str(),
               static_cast<unsigned long long>(out.fileSize));
        return false;
    }
    appLog("pkg: %s ok: content=%s title_id=%s category=%s kind=%s title='%s' app_ver=%s version=%s fpkg=%d "
           "sfo=%d content_type=0x%08X flags=0x%08X file=%llu field430=%llu",
           path.c_str(), out.contentId.c_str(), out.titleId.c_str(), out.category.c_str(), pkgKindName(out.kind),
           out.title.c_str(), out.appVersion.c_str(), out.version.c_str(), out.fpkg ? 1 : 0, out.hasSfo ? 1 : 0,
           out.contentType, out.contentFlags, static_cast<unsigned long long>(out.fileSize),
           static_cast<unsigned long long>(out.packageSize));
    return true;
}
