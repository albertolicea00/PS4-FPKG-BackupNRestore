#include "fs.h"

#include "log.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

namespace fs {

bool exists(const std::string& path) {
    struct stat info{};
    return stat(path.c_str(), &info) == 0;
}

bool isDirectory(const std::string& path) {
    struct stat info{};
    return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
}

bool isRegularFile(const std::string& path) {
    struct stat info{};
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

bool fileSize(const std::string& path, std::uint64_t& size) {
    struct stat info{};
    if (stat(path.c_str(), &info) != 0 || !S_ISREG(info.st_mode) || info.st_size < 0) return false;
    size = static_cast<std::uint64_t>(info.st_size);
    return true;
}

bool list(const std::string& path, std::vector<DirEntry>& out) {
    out.clear();
    DIR* directory = opendir(path.c_str());
    if (!directory) appLog("fs: opendir %s failed errno=%d (%s)", path.c_str(), errno, std::strerror(errno));
    if (!directory) return false;
    while (dirent* entry = readdir(directory)) {
        const std::string name(entry->d_name);
        if (name == "." || name == "..") continue;
        DirEntry item;
        item.name = name;
        struct stat info{};
        const std::string full = join(path, name);
        if (stat(full.c_str(), &info) != 0) {
            appLog("fs: stat %s failed errno=%d", full.c_str(), errno);
            continue;
        }
        item.directory = S_ISDIR(info.st_mode);
        if (!item.directory && !S_ISREG(info.st_mode)) continue;
        item.size = item.directory || info.st_size < 0 ? 0 : static_cast<std::uint64_t>(info.st_size);
        out.push_back(std::move(item));
    }
    closedir(directory);
    appLog("fs: list %s -> %zu entries", path.c_str(), out.size());
    std::sort(out.begin(), out.end(), [](const DirEntry& a, const DirEntry& b) {
        if (a.directory != b.directory) return a.directory;
        return lower(a.name) < lower(b.name);
    });
    return true;
}

bool makeDirectories(const std::string& path) {
    if (path.empty()) return false;
    if (isDirectory(path)) return true;
    const std::string up = parent(path);
    if (!up.empty() && up != path && !makeDirectories(up)) return false;
    if (mkdir(path.c_str(), 0777) == 0) return true;
    const int error = errno;
    if (error == EEXIST && isDirectory(path)) return true;
    appLog("fs: mkdir %s failed errno=%d (%s)", path.c_str(), error, std::strerror(error));
    return false;
}

#ifdef PS4_BUILD
namespace {
// struct statfs as the PS4 (FreeBSD 9) kernel fills it. OpenOrbis' musl
// statvfs() expects a different layout and returns zeros on the console.
struct KernelStatfs {
    std::uint32_t version;
    std::uint32_t type;
    std::uint64_t flags;
    std::uint64_t bsize;
    std::uint64_t iosize;
    std::uint64_t blocks;
    std::uint64_t bfree;
    std::int64_t bavail;
    std::uint64_t files;
    std::int64_t ffree;
    std::uint64_t syncwrites;
    std::uint64_t asyncwrites;
    std::uint64_t syncreads;
    std::uint64_t asyncreads;
    std::uint64_t spare[10];
    std::uint32_t namemax;
    std::uint32_t owner;
    std::int32_t fsid[2];
    char charspare[80];
    char fstypename[16];
    char mntfromname[88];
    char mntonname[88];
};
static_assert(sizeof(KernelStatfs) == 472, "FreeBSD 9 struct statfs layout");
}
extern "C" int _fstatfs(int fd, KernelStatfs* buffer); // libkernel
#endif

Capacity capacity(const std::string& path) {
    Capacity result;
#ifdef PS4_BUILD
    const int fd = open(path.c_str(), O_RDONLY);
    if (fd < 0) appLog("fs: capacity open %s failed errno=%d", path.c_str(), errno);
    if (fd >= 0) {
        KernelStatfs info{};
        const int status = _fstatfs(fd, &info);
        const int error = errno;
        close(fd);
        appLog("fs: _fstatfs %s -> %d errno=%d version=0x%08X type=%u fstype='%.16s' from='%.88s' on='%.88s' "
               "bsize=%llu iosize=%llu blocks=%llu bfree=%llu bavail=%lld flags=0x%llX",
               path.c_str(), status, status ? error : 0, info.version, info.type, info.fstypename, info.mntfromname,
               info.mntonname, static_cast<unsigned long long>(info.bsize), static_cast<unsigned long long>(info.iosize),
               static_cast<unsigned long long>(info.blocks), static_cast<unsigned long long>(info.bfree),
               static_cast<long long>(info.bavail), static_cast<unsigned long long>(info.flags));
        if (status == 0 && info.bsize > 0 && info.blocks > 0) {
            result.known = true;
            result.freeBytes = info.bavail > 0 ? static_cast<std::uint64_t>(info.bavail) * info.bsize : 0;
            result.totalBytes = info.blocks * info.bsize;
            return result;
        }
    }
#endif
    struct statvfs info{};
    const int status = statvfs(path.c_str(), &info);
    appLog("fs: statvfs %s -> %d errno=%d bsize=%lu frsize=%lu blocks=%llu bavail=%llu", path.c_str(), status,
           status ? errno : 0, static_cast<unsigned long>(info.f_bsize), static_cast<unsigned long>(info.f_frsize),
           static_cast<unsigned long long>(info.f_blocks), static_cast<unsigned long long>(info.f_bavail));
    if (status != 0) return result;
    const std::uint64_t unit = info.f_frsize ? info.f_frsize : info.f_bsize;
    if (unit == 0 || info.f_blocks == 0) return result;
    result.known = true;
    result.freeBytes = static_cast<std::uint64_t>(info.f_bavail) * unit;
    result.totalBytes = static_cast<std::uint64_t>(info.f_blocks) * unit;
    return result;
}

bool canWrite(const std::string& directory) {
    const std::string probe = join(directory, ".fpkg-manager-write-test");
    const int fd = open(probe.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd < 0) {
        const int error = errno;
        appLog("fs: write probe open %s failed errno=%d (%s)", probe.c_str(), error, std::strerror(error));
        // A probe left behind by an interrupted session still proves nothing; try to clear it once.
        if (error == EEXIST && unlink(probe.c_str()) == 0) return canWrite(directory);
        return false;
    }
    const char byte = 0;
    const bool wrote = write(fd, &byte, 1) == 1;
    const int writeError = errno;
    const bool closed = close(fd) == 0;
    const bool removed = unlink(probe.c_str()) == 0;
    appLog("fs: write probe %s wrote=%d closed=%d removed=%d errno=%d", directory.c_str(), wrote ? 1 : 0,
           closed ? 1 : 0, removed ? 1 : 0, wrote ? 0 : writeError);
    return wrote && closed && removed;
}

std::string join(const std::string& left, const std::string& right) {
    if (left.empty()) return right;
    if (right.empty()) return left;
    if (left.back() == '/') return left + (right.front() == '/' ? right.substr(1) : right);
    return left + (right.front() == '/' ? right : "/" + right);
}

std::string baseName(const std::string& path) {
    const auto slash = path.find_last_of('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

std::string parent(const std::string& path) {
    std::string trimmed = path;
    while (trimmed.size() > 1 && trimmed.back() == '/') trimmed.pop_back();
    const auto slash = trimmed.find_last_of('/');
    if (slash == std::string::npos) return {};
    if (slash == 0) return "/";
    return trimmed.substr(0, slash);
}

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

bool hasSuffix(const std::string& value, const std::string& suffix) {
    return value.size() >= suffix.size() &&
           lower(value.substr(value.size() - suffix.size())) == lower(suffix);
}

std::string formatBytes(std::uint64_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    int unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), unit == 0 ? "%.0f %s" : "%.1f %s", value, units[unit]);
    return buffer;
}

} // namespace fs
