#pragma once

#include "catalog.h"
#include "i18n.h"

enum class Page {
    Home,
    Backup,
    Restore,
    Installer,
    Settings
};

enum class Action {
    Up,
    Down,
    Left,
    Right,
    Confirm,
    Back,
    Toggle,
    Help,
    PreviousSection,
    NextSection,
    Quit
};

struct AppState {
    Page page = Page::Home;
    int focus = 0;
    bool running = true;
    bool showSafeArea = false;
    bool showButtonHints = true;
    bool crossConfirms = true;
    bool showHelp = false;
    bool controllerConnected = false;
    CatalogSnapshot catalog;
    Language language = Language::English;
};

void dispatch(AppState& state, Action action);
