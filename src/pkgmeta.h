#pragma once

#include <cstdint>
#include <string>

// Package identity read from the PKG header and its embedded param.sfo, never
// from the file name. Layout follows Itemzflow installpkg.h (pkg_header) and
// demo-font.cpp (get_ps4_pkg_offset).
enum class PkgKind { App, Patch, AddOn, Other };

struct PkgInfo {
    std::string path;
    std::string contentId;
    std::string titleId;
    std::string category;   // CATEGORY from param.sfo: gd, gp, ac, ...
    std::string title;
    std::string appVersion; // APP_VER
    std::string version;    // VERSION
    std::uint32_t contentType = 0;
    std::uint32_t contentFlags = 0;
    std::uint64_t packageSize = 0; // header field 0x430; informational only
    std::uint64_t fileSize = 0;    // on disk
    bool fpkg = false;
    bool hasSfo = false;
    PkgKind kind = PkgKind::Other;
};

// Returns false and sets error when the file is not a readable, complete PKG.
bool readPkgInfo(const std::string& path, PkgInfo& out, std::string& error);
const char* pkgKindName(PkgKind kind);
// Compares dotted version strings such as "01.05"; returns <0, 0 or >0.
int compareVersions(const std::string& left, const std::string& right);
