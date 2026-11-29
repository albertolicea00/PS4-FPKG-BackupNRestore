#include "app.h"

namespace {
constexpr int SectionCount = 4;

Page pageForSection(int section) {
    switch (section) {
        case 0: return Page::Backup;
        case 1: return Page::Restore;
        case 2: return Page::Installer;
        default: return Page::Settings;
    }
}

int sectionForPage(Page page) {
    switch (page) {
        case Page::Backup: return 0;
        case Page::Restore: return 1;
        case Page::Installer: return 2;
        case Page::Settings: return 3;
        case Page::Home: return 0;
    }
    return 0;
}

void toggleFocusedSetting(AppState& state, int languageDirection = 1) {
    switch (state.focus) {
        case 0: state.showSafeArea = !state.showSafeArea; break;
        case 1: state.showButtonHints = !state.showButtonHints; break;
        case 2: state.crossConfirms = !state.crossConfirms; break;
        case 3: {
            constexpr int LanguageCount = static_cast<int>(Language::Count);
            const int current = static_cast<int>(state.language);
            state.language = static_cast<Language>((current + languageDirection + LanguageCount) % LanguageCount);
            break;
        }
        default: break;
    }
}
}

void dispatch(AppState& state, Action action) {
    if (action == Action::Quit) {
        state.running = false;
        return;
    }

    if (state.showHelp) {
        if (action == Action::Back || action == Action::Confirm || action == Action::Help)
            state.showHelp = false;
        return;
    }

    if (action == Action::Help) {
        state.showHelp = true;
        return;
    }

    if (action == Action::Back) {
        if (state.page != Page::Home) {
            state.page = Page::Home;
            state.focus = 0;
        }
        return;
    }

    if (action == Action::PreviousSection || action == Action::NextSection) {
        const int step = action == Action::NextSection ? 1 : -1;
        if (state.page == Page::Home) {
            state.focus = (state.focus + step + SectionCount) % SectionCount;
        } else {
            const int section = (sectionForPage(state.page) + step + SectionCount) % SectionCount;
            state.page = pageForSection(section);
            state.focus = 0;
        }
        return;
    }

    if (state.page == Page::Home) {
        switch (action) {
            case Action::Up:
                if (state.focus >= 2) state.focus -= 2;
                break;
            case Action::Down:
                if (state.focus < 2) state.focus += 2;
                break;
            case Action::Left:
                if (state.focus % 2 == 1) --state.focus;
                break;
            case Action::Right:
                if (state.focus % 2 == 0) ++state.focus;
                break;
            case Action::Confirm:
                state.page = pageForSection(state.focus);
                state.focus = 0;
                break;
            default:
                break;
        }
        return;
    }

    if (state.page == Page::Settings) {
        constexpr int SettingCount = 4;
        if (action == Action::Up)
            state.focus = (state.focus + SettingCount - 1) % SettingCount;
        else if (action == Action::Down)
            state.focus = (state.focus + 1) % SettingCount;
        else if (action == Action::Left || action == Action::Right) {
            if (state.focus == 3) toggleFocusedSetting(state, action == Action::Right ? 1 : -1);
            else toggleFocusedSetting(state);
        } else if (action == Action::Confirm || action == Action::Toggle) {
            toggleFocusedSetting(state);
        }
        return;
    }

    if (state.page == Page::Backup && !state.catalog.games.empty()) {
        if (action == Action::Up && state.focus > 0)
            --state.focus;
        else if (action == Action::Down && state.focus + 1 < static_cast<int>(state.catalog.games.size()))
            ++state.focus;
        else if (action == Action::Toggle && state.focus < static_cast<int>(state.catalog.games.size()))
            state.catalog.games[static_cast<std::size_t>(state.focus)].selected =
                !state.catalog.games[static_cast<std::size_t>(state.focus)].selected;
    }
}
