#pragma once

#include "catalog.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// FPKG backup: copies the installed package files as they are. Output layout is
// Itemzflow's Start_Dump(SEL_FPKG) layout so either app can restore it:
//   <usb>/<TitleID>/<TitleID>_base.pkg
//   <usb>/<TitleID>/<TitleID>_patch.pkg
//   <usb>/<TitleID>/<DLC name>.pkg
enum class CopyKind { Base, Patch, AddOn };

struct CopyJob {
    CopyKind kind = CopyKind::Base;
    std::string label;       // package name shown in the UI
    std::string source;
    std::string destination;
    std::uint64_t size = 0;
};

std::vector<CopyJob> planBackup(const GameEntry& game, const std::string& usbRoot);
// Bytes still to be written: files that already exist are skipped, never overwritten.
std::uint64_t bytesToCopy(const std::vector<CopyJob>& jobs);

enum class CopyResult {
    Copied,
    Exists,         // destination already present; left untouched
    Cancelled,
    SourceMissing,
    ReadFailed,
    WriteFailed,
    DiskFull,
    FileTooLarge,   // FAT32 4 GiB limit
    Incomplete,     // final size differs from the source
    FinalizeFailed  // rename from .part failed
};

// progress(bytesCopiedSoFar) returns false to cancel. A partially written file
// keeps the ".part" suffix until it is complete and verified, and is removed
// on failure or cancellation.
CopyResult copyPackage(const CopyJob& job, const std::function<bool(std::uint64_t)>& progress,
                       std::string& detail);
std::string sanitizeFileName(const std::string& name);
