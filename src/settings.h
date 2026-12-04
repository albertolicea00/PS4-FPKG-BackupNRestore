#pragma once

#include "i18n.h"

#include <string>

enum class ConfirmMode { System, Cross, Circle };

struct Settings {
    bool showSafeArea = false;
    bool showButtonHints = true;
    ConfirmMode confirm = ConfirmMode::System;
    Language language = Language::English;
    int destinationUsb = -1; // -1: first writable USB
};

std::string settingsPath();
// Missing or unreadable files leave the defaults in place.
Settings loadSettings();
// Writes to a temporary file and renames it over the previous settings.
bool saveSettings(const Settings& settings);
