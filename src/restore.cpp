#include "restore.h"

#include "fs.h"
#include "log.h"
#include "platform.h"

#include <algorithm>
#include <map>

namespace {
// Folders this app writes that never hold installable packages.
bool skippedFolder(const std::string& name) {
    const std::string lowered = fs::lower(name);
    return lowered == "dumps" || lowered == "system volume information" || lowered.rfind('.', 0) == 0;
}

void collect(const std::string& directory, int depth, std::vector<std::string>& files) {
    std::vector<fs::DirEntry> entries;
    if (!fs::list(directory, entries)) return;
    for (const auto& entry : entries) {
        const std::string full = fs::join(directory, entry.name);
        if (entry.directory) {
            if (depth > 0 && !skippedFolder(entry.name)) collect(full, depth - 1, files);
        } else if (fs::hasSuffix(entry.name, ".pkg")) {
            files.push_back(full);
        }
    }
}

bool cumulative(const PkgInfo& info) {
    constexpr std::uint32_t DeltaPatch = 0x41000000;
    return (info.contentFlags & DeltaPatch) != DeltaPatch;
}
}

void planGroup(BackupGroup& group) {
    group.plan.clear();
    group.notes.clear();
    group.planBytes = 0;
    group.hasBase = false;

    std::vector<const PkgInfo*> bases;
    std::vector<const PkgInfo*> patches;
    std::vector<const PkgInfo*> addons;
    for (const auto& info : group.packages) {
        switch (info.kind) {
            case PkgKind::App: bases.push_back(&info); break;
            case PkgKind::Patch: patches.push_back(&info); break;
            case PkgKind::AddOn: addons.push_back(&info); break;
            case PkgKind::Other: group.notes.push_back({NoteKind::NotPartOfGame, fs::baseName(info.path)}); break;
        }
    }

    auto newest = [](const PkgInfo* left, const PkgInfo* right) {
        const int order = compareVersions(left->appVersion, right->appVersion);
        return order != 0 ? order > 0 : left->path < right->path;
    };
    std::sort(bases.begin(), bases.end(), newest);
    if (!bases.empty()) {
        group.plan.push_back(*bases.front());
        group.hasBase = true;
        for (std::size_t i = 1; i < bases.size(); ++i)
            group.notes.push_back({NoteKind::DuplicateBase, fs::baseName(bases[i]->path)});
    }

    // Prefer the newest cumulative update; a delta update needs the previous one.
    std::stable_sort(patches.begin(), patches.end(), [&](const PkgInfo* left, const PkgInfo* right) {
        if (cumulative(*left) != cumulative(*right)) return cumulative(*left);
        return newest(left, right);
    });
    if (!patches.empty()) {
        group.plan.push_back(*patches.front());
        for (std::size_t i = 1; i < patches.size(); ++i)
            group.notes.push_back({NoteKind::OlderPatch, fs::baseName(patches[i]->path)});
    }

    std::sort(addons.begin(), addons.end(), [](const PkgInfo* left, const PkgInfo* right) {
        return fs::lower(left->title + left->path) < fs::lower(right->title + right->path);
    });
    for (const PkgInfo* addon : addons) group.plan.push_back(*addon);
    for (const auto& item : group.plan) group.planBytes += item.fileSize;
}

RestoreScan scanBackups(const StorageSnapshot& storage) {
    platform::JailbreakScope privileged;
    RestoreScan scan;
    std::map<std::string, BackupGroup> groups;
    for (const auto& device : storage.devices) {
        std::vector<std::string> files;
        collect(device.root, 2, files);
        for (const auto& file : files) {
            PkgInfo info;
            std::string error;
            if (!readPkgInfo(file, info, error)) {
                appLog("restore scan: %s: %s", file.c_str(), error.c_str());
                scan.unreadable.push_back({NoteKind::Unreadable, fs::baseName(file)});
                continue;
            }
            BackupGroup& group = groups[info.titleId];
            group.titleId = info.titleId;
            if ((group.title.empty() || info.kind == PkgKind::App) && !info.title.empty() && info.kind != PkgKind::AddOn)
                group.title = info.title;
            group.packages.push_back(std::move(info));
        }
    }
    for (auto& entry : groups) {
        BackupGroup& group = entry.second;
        if (group.title.empty()) group.title = group.titleId;
        planGroup(group);
        scan.groups.push_back(std::move(group));
    }
    std::sort(scan.groups.begin(), scan.groups.end(), [](const BackupGroup& left, const BackupGroup& right) {
        return fs::lower(left.title) < fs::lower(right.title);
    });
    return scan;
}
