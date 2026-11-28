#include "ui.h"

#include <algorithm>

namespace {
constexpr int Width = 1920;
constexpr int Height = 1080;
constexpr SDL_Color Background{8, 14, 24, 255};
constexpr SDL_Color Panel{15, 25, 39, 255};
constexpr SDL_Color PanelRaised{22, 35, 51, 255};
constexpr SDL_Color Border{39, 58, 77, 255};
constexpr SDL_Color White{240, 246, 250, 255};
constexpr SDL_Color Muted{151, 171, 189, 255};
constexpr SDL_Color Mint{83, 232, 186, 255};
constexpr SDL_Color Blue{104, 184, 255, 255};
constexpr SDL_Color Amber{255, 199, 112, 255};
constexpr SDL_Color DarkMint{16, 56, 51, 255};

SDL_Color withAlpha(SDL_Color color, Uint8 alpha) {
    color.a = alpha;
    return color;
}

const char* pageName(Page page) {
    switch (page) {
        case Page::Home: return "HOME";
        case Page::Backup: return "BACKUP";
        case Page::Restore: return "RESTORE";
        case Page::Installer: return "PACKAGE INSTALLER";
        case Page::Settings: return "SETTINGS";
    }
    return "HOME";
}

const char* pageTitle(Page page) {
    switch (page) {
        case Page::Backup: return "Back up installed FPKGs";
        case Page::Restore: return "Restore a game from USB";
        case Page::Installer: return "Install a local PKG";
        case Page::Settings: return "Make the interface yours";
        case Page::Home: return "Backup. Restore. Install.";
    }
    return "Backup. Restore. Install.";
}
}

Ui::~Ui() {
    release();
}

void Ui::release() {
    for (auto& entry : textCache) {
        if (entry.second.texture) SDL_DestroyTexture(entry.second.texture);
    }
    textCache.clear();
    for (auto* font : fonts) {
        if (font) TTF_CloseFont(font);
    }
    fonts[0] = fonts[1] = fonts[2] = fonts[3] = nullptr;
    renderer = nullptr;
}

bool Ui::load(SDL_Renderer* target, const char* fontPath) {
    renderer = target;
    const int sizes[] = {22, 29, 42, 70};
    for (int i = 0; i < 4; ++i) {
        fonts[i] = TTF_OpenFont(fontPath, sizes[i]);
        if (!fonts[i]) return false;
        if (i >= static_cast<int>(FontSize::Heading))
            TTF_SetFontStyle(fonts[i], TTF_STYLE_BOLD);
    }
    return true;
}

void Ui::fill(int x, int y, int width, int height, SDL_Color color) {
    if (!renderer || width <= 0 || height <= 0) return;
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    const SDL_Rect rect{x, y, width, height};
    SDL_RenderFillRect(renderer, &rect);
}

void Ui::outline(int x, int y, int width, int height, SDL_Color color) {
    if (!renderer || width <= 0 || height <= 0) return;
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    const SDL_Rect rect{x, y, width, height};
    SDL_RenderDrawRect(renderer, &rect);
}

void Ui::line(int x1, int y1, int x2, int y2, SDL_Color color) {
    if (!renderer) return;
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
}

Ui::TextTexture* Ui::getText(const std::string& value, FontSize size, SDL_Color color) {
    const std::string key = std::to_string(static_cast<int>(size)) + ":" +
        std::to_string(color.r) + ":" + std::to_string(color.g) + ":" +
        std::to_string(color.b) + ":" + value;
    auto found = textCache.find(key);
    if (found != textCache.end()) return &found->second;

    SDL_Surface* surface = TTF_RenderUTF8_Blended(fonts[static_cast<int>(size)], value.c_str(), color);
    if (!surface) return nullptr;
    TextTexture rendered;
    rendered.texture = SDL_CreateTextureFromSurface(renderer, surface);
    rendered.width = surface->w;
    rendered.height = surface->h;
    SDL_FreeSurface(surface);
    if (!rendered.texture) return nullptr;
    auto inserted = textCache.emplace(key, rendered);
    return &inserted.first->second;
}

void Ui::text(int x, int y, const std::string& value, FontSize size,
              SDL_Color color, int maxWidth) {
    TextTexture* label = getText(value, size, color);
    if (!label) return;
    SDL_Rect destination{x, y, label->width, label->height};
    if (maxWidth > 0 && destination.w > maxWidth) destination.w = maxWidth;
    SDL_RenderCopy(renderer, label->texture, nullptr, &destination);
}

void Ui::centeredText(int centerX, int y, const std::string& value,
                      FontSize size, SDL_Color color) {
    TextTexture* label = getText(value, size, color);
    if (!label) return;
    text(centerX - label->width / 2, y, value, size, color);
}

void Ui::roundedTag(int x, int y, int width, const std::string& label,
                    SDL_Color foreground, SDL_Color background) {
    fill(x, y, width, 42, background);
    outline(x, y, width, 42, withAlpha(foreground, 90));
    text(x + 16, y + 10, label, FontSize::Small, foreground);
}

void Ui::packageMark(int x, int y, SDL_Color color) {
    outline(x, y + 9, 38, 32, color);
    line(x, y + 18, x + 19, y + 29, color);
    line(x + 38, y + 18, x + 19, y + 29, color);
    line(x + 19, y + 29, x + 19, y + 41, color);
    line(x + 19, y + 29, x + 19, y + 9, color);
}

void Ui::header(const AppState& state) {
    fill(0, 0, Width, 104, Background);
    packageMark(96, 28, Mint);
    text(152, 30, "PS4 FPKG", FontSize::Heading, White);
    text(153, 68, "BACKUP & RESTORE", FontSize::Small, Muted);
    line(96, 103, 1824, 103, Border);

    const SDL_Color status = state.controllerConnected ? Mint : Amber;
    roundedTag(1495, 30, 208, state.controllerConnected ? "CONTROLLER READY" : "CONNECT A CONTROLLER",
               status, Panel);
    roundedTag(1717, 30, 107, "OFFLINE", Blue, Panel);
}

void Ui::footer(const AppState& state) {
    line(96, 957, 1824, 957, Border);
    text(96, 976, "OFFLINE BY DESIGN", FontSize::Small, Mint);
    text(322, 976, "No accounts, remote catalog, or network requests", FontSize::Small, Muted);

    if (!state.showButtonHints) return;
    const int y = 1023;
    text(96, y, "X  SELECT", FontSize::Small, White);
    text(272, y, "O  BACK", FontSize::Small, White);
    text(448, y, "[]  TOGGLE", FontSize::Small, White);
    text(655, y, "TRIANGLE  INFO", FontSize::Small, White);
    text(913, y, "L1 / R1  SECTIONS", FontSize::Small, White);
}

void Ui::home(const AppState& state) {
    text(112, 215, "Your packages,", FontSize::Title, White);
    text(112, 298, "under control.", FontSize::Title, Mint);
    text(116, 405, "One focused place to back up, restore,", FontSize::Body, Muted);
    text(116, 449, "and install your local game packages.", FontSize::Body, Muted);

    fill(116, 545, 500, 156, Panel);
    outline(116, 545, 500, 156, Border);
    roundedTag(142, 566, 175, "PROJECT STATUS", Blue, PanelRaised);
    text(142, 625, "Interface preview", FontSize::Heading, White);
    text(142, 674, "Platform services are not connected yet.", FontSize::Small, Muted);

    constexpr const char* names[] = {"Backup", "Restore", "Package Installer", "Settings"};
    constexpr const char* descriptions[] = {
        "Copy existing FPKG files to USB",
        "Restore packages from a backup",
        "Browse and queue local PKGs",
        "Controller and display preferences"
    };
    constexpr SDL_Color accents[] = {Mint, Blue, Amber, White};
    const int cardX[] = {704, 1260};
    const int cardY[] = {190, 474};
    for (int i = 0; i < 4; ++i) {
        const int x = cardX[i % 2];
        const int y = cardY[i / 2];
        const bool selected = state.focus == i;
        fill(x, y, 532, 250, selected ? PanelRaised : Panel);
        outline(x, y, 532, 250, selected ? accents[i] : Border);
        if (selected) fill(x, y, 6, 250, accents[i]);

        roundedTag(x + 28, y + 24, 122, i < 3 ? "MAIN MENU" : "PREFERENCES",
                   accents[i], Background);
        packageMark(x + 445, y + 35, accents[i]);
        text(x + 28, y + 88, names[i], FontSize::Heading, White);
        text(x + 28, y + 145, descriptions[i], FontSize::Small, Muted, 445);
        text(x + 28, y + 207, selected ? "PRESS X TO OPEN" : "SELECT TO OPEN",
             FontSize::Small, selected ? accents[i] : Muted);
    }

    roundedTag(704, 766, 532, "BACKUP IS DIFFERENT FROM A GAME DUMP", Amber, Panel);
    text(704, 824, "A dump extracts game contents and may not be an installable PKG.",
         FontSize::Small, Muted, 1060);
}

void Ui::section(const AppState& state) {
    const int x = 112;
    const int y = 176;
    fill(x, y, 1696, 680, Panel);
    outline(x, y, 1696, 680, Border);

    text(x + 52, y + 42, pageName(state.page), FontSize::Small, Mint);
    text(x + 52, y + 95, pageTitle(state.page), FontSize::Title, White);
    const char* badge = state.page == Page::Backup ? "BACKUP ADAPTER PENDING" : "PLATFORM ADAPTER PENDING";
    roundedTag(x + 1290, y + 52, 330, badge, Amber, Background);

    line(x + 52, y + 197, x + 1644, y + 197, Border);
    const char* first = "This screen is part of the native interface shell.";
    const char* second = "The existing Itemzflow operation is not wired into this build yet.";
    const char* detail = "No scan, copy, dump, or installation has been started.";
    if (state.page == Page::Backup) {
        first = state.catalog.games.empty() ? "No installed titles were found." : "Installed titles from local metadata.";
        second = state.catalog.status.c_str();
        detail = "Square marks titles. Backup copying is not connected yet.";
    } else if (state.page == Page::Restore) {
        first = "Connected USB backups and package metadata will appear here.";
        second = "The restore planner will order base game, update, and add-on packages.";
        detail = "Package type and compatibility must come from metadata where available.";
    } else if (state.page == Page::Installer) {
        first = "A local USB PKG browser and package details will appear here.";
        second = "The installer will use the native service and its actual completion status.";
        detail = "No network access is required or used by this application shell.";
    }

    if (state.page == Page::Backup && !state.catalog.games.empty()) {
        text(x + 52, y + 220, "Installed titles", FontSize::Heading, White);
        const std::size_t firstIndex = state.focus >= 5 ? static_cast<std::size_t>(state.focus - 4) : 0;
        const std::size_t lastIndex = std::min(state.catalog.games.size(), firstIndex + 6);
        for (std::size_t i = firstIndex; i < lastIndex; ++i) {
            const int rowY = y + 286 + static_cast<int>(i - firstIndex) * 54;
            const bool focused = static_cast<int>(i) == state.focus;
            const auto& game = state.catalog.games[i];
            fill(x + 52, rowY, 1592, 46, focused ? PanelRaised : Background);
            outline(x + 52, rowY, 1592, 46, focused ? Mint : Border);
            text(x + 72, rowY + 9, game.selected ? "[X]" : "[ ]", FontSize::Small,
                 game.selected ? Mint : Muted);
            text(x + 145, rowY + 8, game.name, FontSize::Small, White, 660);
            text(x + 810, rowY + 9, game.titleId, FontSize::Small, Muted);
            text(x + 1010, rowY + 9, game.version.empty() ? "Version unavailable" : game.version,
                 FontSize::Small, Muted);
            const char* packageType = !game.fpkgKnown ? "TYPE UNKNOWN" : (game.fpkg ? "FPKG" : "RETAIL PKG");
            roundedTag(x + 1390, rowY + 2, 184, packageType,
                       game.fpkgKnown && game.fpkg ? Mint : Amber, Panel);
            if (!game.patchPath.empty())
                text(x + 1230, rowY + 9, "PATCH", FontSize::Small, Blue);
        }
        text(x + 52, y + 626, detail, FontSize::Small, Muted);
    } else {
        text(x + 52, y + 245, first, FontSize::Heading, White);
        text(x + 52, y + 316, second, FontSize::Body, Muted);
        text(x + 52, y + 369, detail, FontSize::Body, Muted);

        fill(x + 52, y + 471, 1592, 128, Background);
        outline(x + 52, y + 471, 1592, 128, Border);
        text(x + 80, y + 495, "CURRENT STATE", FontSize::Small, Blue);
        text(x + 80, y + 538, "Idle - no operation has been queued", FontSize::Body, White);
    }
}

void Ui::settings(const AppState& state) {
    const int x = 112;
    const int y = 176;
    fill(x, y, 1696, 680, Panel);
    outline(x, y, 1696, 680, Border);
    text(x + 52, y + 42, "SETTINGS", FontSize::Small, Mint);
    text(x + 52, y + 95, pageTitle(Page::Settings), FontSize::Title, White);
    text(x + 52, y + 182, "These interface preferences apply for this session.", FontSize::Body, Muted);

    constexpr const char* labels[] = {
        "Show television safe-area guide",
        "Show controller button hints",
        "Cross confirms / Circle goes back"
    };
    const bool values[] = {state.showSafeArea, state.showButtonHints, state.crossConfirms};
    for (int i = 0; i < 3; ++i) {
        const int rowY = y + 258 + i * 104;
        const bool selected = state.focus == i;
        fill(x + 52, rowY, 1592, 82, selected ? PanelRaised : Background);
        outline(x + 52, rowY, 1592, 82, selected ? Mint : Border);
        text(x + 82, rowY + 23, labels[i], FontSize::Body, selected ? White : Muted);
        const SDL_Color valueColor = values[i] ? Mint : Muted;
        roundedTag(x + 1450, rowY + 19, 150, values[i] ? "ON" : "OFF", valueColor,
                   values[i] ? DarkMint : Panel);
    }

    text(x + 52, y + 610, "The app does not connect to the internet.", FontSize::Small, Blue);
}

void Ui::safeAreaOverlay() {
    outline(64, 64, Width - 128, Height - 128, withAlpha(Mint, 180));
    outline(96, 96, Width - 192, Height - 192, withAlpha(Blue, 150));
}

void Ui::helpOverlay() {
    fill(0, 0, Width, Height, withAlpha(Background, 220));
    fill(360, 260, 1200, 560, PanelRaised);
    outline(360, 260, 1200, 560, Mint);
    text(420, 316, "Controller guide", FontSize::Title, White);
    line(420, 405, 1500, 405, Border);
    text(420, 450, "D-Pad / left stick    Move focus", FontSize::Body, White);
    text(420, 508, "Cross                  Select / confirm", FontSize::Body, White);
    text(420, 566, "Circle                 Go back", FontSize::Body, White);
    text(420, 624, "Square                 Toggle selected setting", FontSize::Body, White);
    text(420, 682, "Triangle               Show or close this guide", FontSize::Body, White);
    text(420, 756, "L1 / R1                Move between sections", FontSize::Body, White);
}

void Ui::render(const AppState& state) {
    SDL_SetRenderDrawColor(renderer, Background.r, Background.g, Background.b, Background.a);
    SDL_RenderClear(renderer);
    header(state);
    if (state.page == Page::Home)
        home(state);
    else if (state.page == Page::Settings)
        settings(state);
    else
        section(state);
    footer(state);
    if (state.showSafeArea) safeAreaOverlay();
    if (state.showHelp) helpOverlay();
}
