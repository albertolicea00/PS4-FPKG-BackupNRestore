#pragma once

#include "i18n.h"

#include <vector>

// Long-form help for the Information page of each Home section.
struct InfoBlock {
    bool heading;
    const char* text;
};

// section: 0 Backup, 1 Restore, 2 Install PKG, 3 Settings. English and
// Spanish are written out; other languages fall back to English.
const std::vector<InfoBlock>& infoContent(int section, Language language);
