#pragma once

#include <string>
#include <vector>

struct GameEntry {
    std::string titleId;
    std::string name;
    std::string version;
    std::string packagePath;
    std::string patchPath;
    std::string iconPath;
    bool fpkg = false;
    bool fpkgKnown = false;
    bool selected = false;
};

struct CatalogSnapshot {
    std::vector<GameEntry> games;
    std::string status;
};

CatalogSnapshot scanInstalledGames();
