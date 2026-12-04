#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Small POSIX file helpers shared by the PS4 and desktop builds.
namespace fs {

struct DirEntry {
    std::string name;
    bool directory = false;
    std::uint64_t size = 0;
};

struct Capacity {
    bool known = false;
    std::uint64_t freeBytes = 0;
    std::uint64_t totalBytes = 0;
};

bool exists(const std::string& path);
bool isDirectory(const std::string& path);
bool isRegularFile(const std::string& path);
bool fileSize(const std::string& path, std::uint64_t& size);
// Lists a directory without "." and "..". Returns false if it cannot be opened.
bool list(const std::string& path, std::vector<DirEntry>& out);
// Creates every missing component of path. Existing directories are fine.
bool makeDirectories(const std::string& path);
Capacity capacity(const std::string& path);
// Creates and removes a probe file to prove the directory accepts writes.
bool canWrite(const std::string& directory);
std::string join(const std::string& left, const std::string& right);
std::string baseName(const std::string& path);
std::string parent(const std::string& path);
std::string lower(std::string value);
bool hasSuffix(const std::string& value, const std::string& suffix);
std::string formatBytes(std::uint64_t bytes);

} // namespace fs
