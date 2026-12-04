#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct DlcEntry {
    std::string name;        // from the system add-on database, or the package title
    std::string contentId;
    std::string packagePath; // installed ac.pkg
    std::uint64_t size = 0;
};

struct GameEntry {
    std::string titleId;
    std::string name;
    std::string version;
    std::string packagePath;
    std::string patchPath;
    std::string patchVersion;
    std::string iconPath;
    std::uint64_t baseSize = 0;
    std::uint64_t patchSize = 0;
    std::vector<DlcEntry> dlc;
    bool fpkg = false;
    bool fpkgKnown = false;
    bool selected = false;

    std::uint64_t totalSize() const;
};

struct CatalogSnapshot {
    std::vector<GameEntry> games;
    std::string status;
    bool accessible = false;
};

CatalogSnapshot scanInstalledGames();
