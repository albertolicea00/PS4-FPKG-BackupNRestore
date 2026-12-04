#pragma once

#include "pkgmeta.h"
#include "storage.h"

#include <string>
#include <vector>

// Backups on USB grouped by the Title ID inside each package header. Works for
// Itemzflow's <TitleID>/ folders, this app's (same layout) and loose PKGs.
enum class NoteKind { OlderPatch, NotPartOfGame, Unreadable, DuplicateBase };

struct RestoreNote {
    NoteKind kind;
    std::string subject; // file name
};

struct BackupGroup {
    std::string titleId;
    std::string title;
    std::vector<PkgInfo> packages;   // everything found for this Title ID
    std::vector<PkgInfo> plan;       // install order: base, update, add-ons
    std::vector<RestoreNote> notes;
    bool hasBase = false;
    std::uint64_t planBytes = 0;
};

struct RestoreScan {
    std::vector<BackupGroup> groups;
    std::vector<RestoreNote> unreadable;
};

RestoreScan scanBackups(const StorageSnapshot& storage);
// Exposed for tests: orders one group's packages and records what was left out.
void planGroup(BackupGroup& group);
