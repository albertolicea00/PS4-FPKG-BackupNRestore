#include "settings.h"

#include "fs.h"
#include "log.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

namespace {
std::string dataDirectory() {
#ifdef PS4_BUILD
    return "/data/PS4-FPKG-Backup-n-Restore";
#else
    const char* custom = std::getenv("FPKG_DATA_DIR");
    return custom && *custom ? custom : ".";
#endif
}

bool parseBool(const std::string& value, bool fallback) {
    if (value == "1" || value == "true") return true;
    if (value == "0" || value == "false") return false;
    return fallback;
}
}

std::string settingsPath() {
    return fs::join(dataDirectory(), "settings.ini");
}

Settings loadSettings() {
    Settings settings;
    std::ifstream file(settingsPath());
    if (!file) return settings;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto equals = line.find('=');
        if (line.empty() || line[0] == '#' || equals == std::string::npos) continue;
        const std::string key = line.substr(0, equals);
        const std::string value = line.substr(equals + 1);
        if (key == "safe_area") settings.showSafeArea = parseBool(value, settings.showSafeArea);
        else if (key == "button_hints") settings.showButtonHints = parseBool(value, settings.showButtonHints);
        else if (key == "confirm") {
            if (value == "cross") settings.confirm = ConfirmMode::Cross;
            else if (value == "circle") settings.confirm = ConfirmMode::Circle;
            else settings.confirm = ConfirmMode::System;
        } else if (key == "language") {
            const int index = std::atoi(value.c_str());
            if (index >= 0 && index < static_cast<int>(Language::Count))
                settings.language = static_cast<Language>(index);
        } else if (key == "destination_usb") {
            const int index = std::atoi(value.c_str());
            settings.destinationUsb = index >= 0 && index < 8 ? index : -1;
        }
    }
    return settings;
}

bool saveSettings(const Settings& settings) {
    const std::string directory = dataDirectory();
    if (!fs::makeDirectories(directory)) {
        appLog("settings: cannot create %s", directory.c_str());
        return false;
    }
    const std::string target = settingsPath();
    const std::string temporary = target + ".tmp";
    std::FILE* file = std::fopen(temporary.c_str(), "wb");
    if (!file) {
        appLog("settings: cannot write %s", temporary.c_str());
        return false;
    }
    const char* confirm = settings.confirm == ConfirmMode::Cross ? "cross" :
                          settings.confirm == ConfirmMode::Circle ? "circle" : "system";
    const int written = std::fprintf(file,
        "# PS4 FPKG Backup & Restore settings\nsafe_area=%d\nbutton_hints=%d\nconfirm=%s\nlanguage=%d\ndestination_usb=%d\n",
        settings.showSafeArea ? 1 : 0, settings.showButtonHints ? 1 : 0, confirm,
        static_cast<int>(settings.language), settings.destinationUsb);
    const bool closed = std::fclose(file) == 0;
    appLog("settings: writing %s (written=%d closed=%d)", target.c_str(), written, closed ? 1 : 0);
    if (written <= 0 || !closed || std::rename(temporary.c_str(), target.c_str()) != 0) {
        std::remove(temporary.c_str());
        appLog("settings: save failed");
        return false;
    }
    return true;
}
