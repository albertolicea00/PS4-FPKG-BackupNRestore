#include "backup.h"

#include "fs.h"
#include "log.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <memory>
#include <unistd.h>

namespace {
constexpr std::size_t BufferBytes = 4 * 1024 * 1024;
constexpr std::uint64_t Fat32Limit = 0xFFFFFFFFull;

bool writeAll(int fd, const char* data, std::size_t size, int& error) {
    while (size > 0) {
        const ssize_t written = write(fd, data, size);
        if (written < 0) {
            if (errno == EINTR) continue;
            error = errno;
            return false;
        }
        if (written == 0) {
            error = EIO;
            return false;
        }
        data += written;
        size -= static_cast<std::size_t>(written);
    }
    return true;
}

CopyResult writeError(int error, std::uint64_t offset, std::string& detail) {
    detail = std::strerror(error);
    if (error == ENOSPC) return CopyResult::DiskFull;
    if (error == EFBIG || (offset >= Fat32Limit - BufferBytes && error == EINVAL)) return CopyResult::FileTooLarge;
    return CopyResult::WriteFailed;
}
}

std::string sanitizeFileName(const std::string& name) {
    std::string result;
    for (const unsigned char c : name) {
        if (c < 0x20 || std::strchr("/\\:*?\"<>|", c)) result.push_back('_');
        else result.push_back(static_cast<char>(c));
    }
    while (!result.empty() && (result.back() == ' ' || result.back() == '.')) result.pop_back();
    if (result.empty()) result = "addon";
    if (result.size() > 200) result.resize(200);
    return result;
}

std::vector<CopyJob> planBackup(const GameEntry& game, const std::string& usbRoot) {
    std::vector<CopyJob> jobs;
    const std::string folder = fs::join(usbRoot, game.titleId);
    jobs.push_back({CopyKind::Base, game.titleId + "_base.pkg", game.packagePath,
                    fs::join(folder, game.titleId + "_base.pkg"), game.baseSize});
    if (!game.patchPath.empty())
        jobs.push_back({CopyKind::Patch, game.titleId + "_patch.pkg", game.patchPath,
                        fs::join(folder, game.titleId + "_patch.pkg"), game.patchSize});
    for (const auto& dlc : game.dlc) {
        std::string name = sanitizeFileName(dlc.name) + ".pkg";
        for (const auto& job : jobs) {
            if (fs::lower(fs::baseName(job.destination)) == fs::lower(name)) {
                name = sanitizeFileName(dlc.name + " " + (dlc.contentId.empty() ? fs::baseName(fs::parent(dlc.packagePath)) : dlc.contentId)) + ".pkg";
                break;
            }
        }
        jobs.push_back({CopyKind::AddOn, name, dlc.packagePath, fs::join(folder, name), dlc.size});
    }
    return jobs;
}

std::uint64_t bytesToCopy(const std::vector<CopyJob>& jobs) {
    std::uint64_t total = 0;
    for (const auto& job : jobs)
        if (!fs::exists(job.destination)) total += job.size;
    return total;
}

CopyResult copyPackage(const CopyJob& job, const std::function<bool(std::uint64_t)>& progress,
                       std::string& detail) {
    detail.clear();
    if (fs::exists(job.destination)) return CopyResult::Exists;
    std::uint64_t sourceSize = 0;
    if (!fs::fileSize(job.source, sourceSize)) {
        detail = job.source;
        return CopyResult::SourceMissing;
    }
    if (!fs::makeDirectories(fs::parent(job.destination))) {
        detail = std::strerror(errno);
        return CopyResult::WriteFailed;
    }

    const std::string partial = job.destination + ".part";
    // A leftover .part is an incomplete copy from an interrupted session of this
    // app, never a finished backup, so it is replaced.
    if (fs::exists(partial) && unlink(partial.c_str()) != 0) {
        detail = std::strerror(errno);
        return CopyResult::WriteFailed;
    }

    const int in = open(job.source.c_str(), O_RDONLY);
    if (in < 0) {
        detail = std::strerror(errno);
        return CopyResult::SourceMissing;
    }
    const int out = open(partial.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (out < 0) {
        const int error = errno;
        close(in);
        return writeError(error, 0, detail);
    }

    std::unique_ptr<char[]> buffer(new (std::nothrow) char[BufferBytes]);
    CopyResult result = CopyResult::Copied;
    std::uint64_t copied = 0;
    if (!buffer) {
        detail = "out of memory";
        result = CopyResult::ReadFailed;
    }
    while (result == CopyResult::Copied) {
        const ssize_t got = read(in, buffer.get(), BufferBytes);
        if (got < 0) {
            if (errno == EINTR) continue;
            detail = std::strerror(errno);
            result = CopyResult::ReadFailed;
            break;
        }
        if (got == 0) break;
        int error = 0;
        if (!writeAll(out, buffer.get(), static_cast<std::size_t>(got), error)) {
            result = writeError(error, copied, detail);
            if (copied + static_cast<std::uint64_t>(got) > Fat32Limit && result == CopyResult::WriteFailed)
                result = CopyResult::FileTooLarge;
            break;
        }
        copied += static_cast<std::uint64_t>(got);
        if (progress && !progress(copied)) {
            result = CopyResult::Cancelled;
            break;
        }
    }

    close(in);
    if (result == CopyResult::Copied && fsync(out) != 0) result = writeError(errno, copied, detail);
    if (close(out) != 0 && result == CopyResult::Copied) result = writeError(errno, copied, detail);

    std::uint64_t written = 0;
    if (result == CopyResult::Copied && (!fs::fileSize(partial, written) || written != sourceSize || copied != sourceSize)) {
        detail = std::to_string(written) + " of " + std::to_string(sourceSize) + " bytes";
        result = CopyResult::Incomplete;
    }
    if (result == CopyResult::Copied) {
        // rename() replaces an existing target on POSIX, so check once more that
        // nothing appeared at the final name while copying.
        if (fs::exists(job.destination)) {
            result = CopyResult::Exists;
        } else if (rename(partial.c_str(), job.destination.c_str()) != 0) {
            detail = std::strerror(errno);
            result = CopyResult::FinalizeFailed;
        } else {
            return CopyResult::Copied;
        }
    }
    unlink(partial.c_str());
    appLog("copy %s -> %s failed (%d): %s", job.source.c_str(), job.destination.c_str(),
           static_cast<int>(result), detail.c_str());
    return result;
}
