#include "ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace {
constexpr int Width = 1920;
constexpr int Height = 1080;
constexpr SDL_Color Background{6, 26, 61, 255};
constexpr SDL_Color Panel{8, 33, 72, 255};
constexpr SDL_Color PanelRaised{17, 64, 119, 255};
constexpr SDL_Color Border{48, 92, 145, 255};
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

const char* pageTitle(Page page, Language language) {
    switch (page) {
        case Page::Backup: return tr(language, TextId::PageBackupTitle);
        case Page::Restore: return tr(language, TextId::PageRestoreTitle);
        case Page::Installer: return tr(language, TextId::PageInstallerTitle);
        case Page::Settings: return tr(language, TextId::PageSettingsTitle);
        case Page::Home: return tr(language, TextId::PageHomeTitle);
    }
    return tr(language, TextId::PageHomeTitle);
}

const char* sectionLabel(Page page, Language language) {
    switch (page) {
        case Page::Backup:
            switch (language) {
                case Language::Spanish: return "COPIA";
                case Language::Portuguese: return "CÓPIA";
                case Language::French: return "SAUVEGARDE";
                case Language::German: return "SICHERUNG";
                case Language::Italian: return "BACKUP";
                default: return "BACKUP";
            }
        case Page::Restore:
            switch (language) {
                case Language::Spanish: return "RESTAURAR";
                case Language::Portuguese: return "RESTAURAR";
                case Language::French: return "RESTAURATION";
                case Language::German: return "WIEDERHERSTELLEN";
                case Language::Italian: return "RIPRISTINO";
                default: return "RESTORE";
            }
        case Page::Installer:
            switch (language) {
                case Language::Spanish: return "INSTALAR PKG";
                case Language::Portuguese: return "INSTALAR PKG";
                case Language::French: return "INSTALLER PKG";
                case Language::German: return "PKG-INSTALLER";
                case Language::Italian: return "INSTALLA PKG";
                default: return "PACKAGE INSTALLER";
            }
        case Page::Settings:
            switch (language) {
                case Language::Spanish: return "AJUSTES";
                case Language::Portuguese: return "CONFIGURAÇÕES";
                case Language::French: return "PARAMÈTRES";
                case Language::German: return "EINSTELLUNGEN";
                case Language::Italian: return "IMPOSTAZIONI";
                default: return "SETTINGS";
            }
        case Page::Home: return "HOME";
    }
    return "HOME";
}

Page menuPage(int index) {
    switch (index) {
        case 0: return Page::Backup;
        case 1: return Page::Restore;
        case 2: return Page::Installer;
        default: return Page::Settings;
    }
}

const char* catalogStatus(const AppState& state) {
    if (state.catalog.status == "Installed-title scan complete")
        return tr(state.language, TextId::CatalogScanComplete);
    if (state.catalog.status == "Unable to access installed-title paths")
        return tr(state.language, TextId::CatalogAccessFail);
    return tr(state.language, TextId::CatalogPs4Only);
}

float cubic(float a, float b, float c, float d, float t) {
    const float u = 1.0f - t;
    return u*u*u*a + 3*u*u*t*b + 3*u*t*t*c + t*t*t*d;
}

float waveFillEdge(float x) {
    const bool secondCurve = x > 1100.0f;
    const float x0 = secondCurve ? 1100.0f : -50.0f;
    const float x1 = secondCurve ? 1500.0f : 300.0f;
    const float x2 = secondCurve ? 1800.0f : 700.0f;
    const float x3 = secondCurve ? 1980.0f : 1100.0f;
    const float y0 = secondCurve ? 720.0f : 720.0f;
    const float y1 = secondCurve ? 600.0f : 620.0f;
    const float y2 = secondCurve ? 560.0f : 840.0f;
    const float y3 = secondCurve ? 650.0f : 720.0f;
    float low = 0.0f;
    float high = 1.0f;
    for (int i = 0; i < 20; ++i) {
        const float middle = (low + high) * 0.5f;
        if (cubic(x0, x1, x2, x3, middle) < x) low = middle;
        else high = middle;
    }
    return cubic(y0, y1, y2, y3, (low + high) * 0.5f);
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
    if (backgroundTexture) SDL_DestroyTexture(backgroundTexture);
    backgroundTexture = nullptr;
    for (auto* font : fonts) {
        if (font) TTF_CloseFont(font);
    }
    for (auto& font : fonts) font = nullptr;
    renderer = nullptr;
}

bool Ui::load(SDL_Renderer* target, const char* fontPath) {
    renderer = target;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const int sizes[] = {16, 22, 34, 56, 44, 26, 40};
    for (int i = 0; i < 7; ++i) {
        fonts[i] = TTF_OpenFont(fontPath, sizes[i]);
        if (!fonts[i]) return false;
        if (i == static_cast<int>(FontSize::Heading))
            TTF_SetFontStyle(fonts[i], TTF_STYLE_BOLD);
    }

    SDL_Surface* background = SDL_CreateRGBSurfaceWithFormat(0, Width, Height, 32, SDL_PIXELFORMAT_RGBA32);
    if (!background) return false;
    if (SDL_MUSTLOCK(background) && SDL_LockSurface(background) < 0) {
        SDL_FreeSurface(background);
        return false;
    }
    auto* pixels = static_cast<Uint32*>(background->pixels);
    const int stride = background->pitch / static_cast<int>(sizeof(Uint32));
    std::array<float, Width> waveEdges{};
    for (int x = 0; x < Width; ++x) waveEdges[x] = waveFillEdge(static_cast<float>(x));
    for (int y = 0; y < Height; ++y) {
        const float py = (static_cast<float>(y) + 0.5f) / Height;
        const float radiusY = (py - 0.10f) / 0.90f;
        for (int x = 0; x < Width; ++x) {
            const float px = (static_cast<float>(x) + 0.5f) / Width;
            const float radiusX = (px - 0.70f) / 1.20f;
            const float radius = std::sqrt(radiusX * radiusX + radiusY * radiusY);
            constexpr float stops[] = {0.0f, 0.32f, 0.62f, 1.0f};
            constexpr SDL_Color colors[] = {{42, 111, 196, 255}, {21, 74, 147, 255},
                                            {11, 44, 99, 255}, {6, 26, 61, 255}};
            int stop = 0;
            while (stop < 2 && radius > stops[stop + 1]) ++stop;
            const float amount = std::clamp((radius - stops[stop]) /
                (stops[stop + 1] - stops[stop]), 0.0f, 1.0f);
            auto channel = [amount](Uint8 first, Uint8 second) {
                return static_cast<int>(first + (static_cast<float>(second) - first) * amount);
            };
            int red = channel(colors[stop].r, colors[stop + 1].r);
            int green = channel(colors[stop].g, colors[stop + 1].g);
            int blue = channel(colors[stop].b, colors[stop + 1].b);
            if (static_cast<float>(y) >= waveEdges[x]) {
                red += (255 - red) * 3 / 100;
                green += (255 - green) * 3 / 100;
                blue += (255 - blue) * 3 / 100;
            }
            pixels[y * stride + x] = SDL_MapRGBA(background->format,
                static_cast<Uint8>(red), static_cast<Uint8>(green), static_cast<Uint8>(blue), 255);
        }
    }
    if (SDL_MUSTLOCK(background)) SDL_UnlockSurface(background);
    backgroundTexture = SDL_CreateTextureFromSurface(renderer, background);
    SDL_FreeSurface(background);
    if (!backgroundTexture) return false;
    SDL_SetTextureBlendMode(backgroundTexture, SDL_BLENDMODE_NONE);
    return true;
}

void Ui::fill(int x, int y, int width, int height, SDL_Color color) {
    if (!renderer || width <= 0 || height <= 0) return;
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    const SDL_Rect rect{x, y, width, height};
    SDL_RenderFillRect(renderer, &rect);
}

void Ui::gradientRect(int x, int y, int width, int height, SDL_Color top, SDL_Color bottom) {
    if (!renderer || width <= 0 || height <= 0) return;
    constexpr int bandHeight = 3;
    for (int offset = 0; offset < height; offset += bandHeight) {
        const float amount = static_cast<float>(offset) / static_cast<float>(std::max(1, height - 1));
        const auto blend = [amount](Uint8 first, Uint8 second) {
            return static_cast<Uint8>(first + (static_cast<float>(second) - first) * amount);
        };
        fill(x, y + offset, width, std::min(bandHeight, height - offset),
             {blend(top.r, bottom.r), blend(top.g, bottom.g), blend(top.b, bottom.b),
              blend(top.a, bottom.a)});
    }
}

void Ui::sceneBackground() {
    if (backgroundTexture) SDL_RenderCopy(renderer, backgroundTexture, nullptr, nullptr);
}

void Ui::waves() {
    struct Point { float x; float y; };
    const int offsets[] = {40, 80, 130};
    const Uint8 alphas[] = {100, 58, 34};
    for (std::size_t wave = 0; wave < std::size(offsets); ++wave) {
        const float offset = static_cast<float>(offsets[wave]);
        const Point p[] = {{-50, 720 + offset}, {300, 620 + offset}, {700, 840 + offset},
                           {1100, 720 + offset}, {1500, 600 + offset}, {1800, 560 + offset},
                           {1980, 650 + offset}};
        std::vector<SDL_Point> points;
        points.reserve(121);
        for (int i = 0; i <= 120; ++i) {
            const bool second = i > 60;
            const float t = second ? static_cast<float>(i - 60) / 60.0f : static_cast<float>(i) / 60.0f;
            const int start = second ? 3 : 0;
            points.push_back({
                static_cast<int>(cubic(p[start].x, p[start+1].x, p[start+2].x, p[start+3].x, t)),
                static_cast<int>(cubic(p[start].y, p[start+1].y, p[start+2].y, p[start+3].y, t))
            });
        }
        SDL_SetRenderDrawColor(renderer, 159, 212, 255, alphas[wave]);
        SDL_RenderDrawLines(renderer, points.data(), static_cast<int>(points.size()));
    }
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

void Ui::circleMark(int centerX, int centerY, int radius, SDL_Color color) {
    std::array<SDL_Point, 33> points{};
    for (int i = 0; i <= 32; ++i) {
        const float angle = static_cast<float>(i) * 6.2831853f / 32.0f;
        points[static_cast<std::size_t>(i)] = {
            centerX + static_cast<int>(std::lround(std::cos(angle) * radius)),
            centerY + static_cast<int>(std::lround(std::sin(angle) * radius))
        };
    }
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderDrawLines(renderer, points.data(), static_cast<int>(points.size()));
}

void Ui::triangleMark(int x, int y, int size, SDL_Color color) {
    line(x + size / 2, y, x + size, y + size, color);
    line(x + size, y + size, x, y + size, color);
    line(x, y + size, x + size / 2, y, color);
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

void Ui::tileIcon(int index, int x, int y, SDL_Color color, int size) {
    const float scale = static_cast<float>(size) / 48.0f;
    const auto at = [scale](int value) { return static_cast<int>(std::lround(value * scale)); };
    const auto drawLine = [this, x, y, &at, color](int x1, int y1, int x2, int y2) {
        line(x + at(x1), y + at(y1), x + at(x2), y + at(y2), color);
    };
    if (index == 0) {
        drawLine(24, 0, 24, 42);
        drawLine(8, 27, 24, 43);
        drawLine(40, 27, 24, 43);
        drawLine(3, 54, 45, 54);
        drawLine(3, 54, 3, 48);
        drawLine(45, 54, 45, 48);
    } else if (index == 1) {
        drawLine(24, 43, 24, 2);
        drawLine(8, 18, 24, 2);
        drawLine(40, 18, 24, 2);
        drawLine(3, 54, 45, 54);
        drawLine(3, 54, 3, 48);
        drawLine(45, 54, 45, 48);
    } else if (index == 2) {
        const int left = x + at(6);
        const int top = y + at(12);
        const int width = at(38);
        const int height = at(32);
        outline(left, top, width, height, color);
        drawLine(6, 21, 25, 32);
        drawLine(44, 21, 25, 32);
        drawLine(25, 32, 25, 44);
        drawLine(25, 32, 25, 12);
    } else {
        constexpr int radius = 21;
        std::array<SDL_Point, 13> gear{};
        for (std::size_t i = 0; i < gear.size(); ++i) {
            const float angle = static_cast<float>(i) * 6.2831853f / 12.0f;
            gear[i] = {x + at(24 + static_cast<int>(std::cos(angle) * radius)),
                       y + at(28 + static_cast<int>(std::sin(angle) * radius))};
        }
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderDrawLines(renderer, gear.data(), static_cast<int>(gear.size()));
        for (int i = 0; i < 8; ++i) {
            const float angle = static_cast<float>(i) * 6.2831853f / 8.0f;
            drawLine(24 + static_cast<int>(std::cos(angle) * 24),
                     28 + static_cast<int>(std::sin(angle) * 24),
                     24 + static_cast<int>(std::cos(angle) * 30),
                     28 + static_cast<int>(std::sin(angle) * 30));
        }
    }
}

void Ui::header(const AppState& state) {
    const SDL_Color status = state.controllerConnected ? Mint : Amber;
    if (state.controllerConnected) {
        for (int y = -7; y <= 7; ++y) {
            const int halfWidth = static_cast<int>(std::sqrt(49 - y * y));
            fill(131 - halfWidth, 45 + y, halfWidth * 2 + 1, 1, status);
        }
    } else {
        circleMark(131, 45, 8, status);
    }
    text(155, 34, tr(state.language, state.controllerConnected ? TextId::ControllerReady : TextId::ConnectController),
         FontSize::Body, White);
    circleMark(451, 45, 8, Blue);
    text(475, 34, tr(state.language, TextId::Offline), FontSize::Body, White);
    centeredText(1640, 34, "FPKG Backup & Restore", FontSize::Brand, White);
}

void Ui::footer(const AppState& state) {
    fill(0, 996, Width, 84, withAlpha({3, 14, 36, 255}, 90));
    if (state.showButtonHints) {
        const int y = 1023;
        text(120, y, "X", FontSize::Body, Blue);
        text(157, y, tr(state.language, state.page == Page::Backup ? TextId::BackupPending : TextId::Select),
             FontSize::Body, state.page == Page::Backup ? Amber : White);
        if (state.page == Page::Backup) {
            outline(340, y + 3, 19, 19, Mint);
            text(379, y, tr(state.language, TextId::Toggle), FontSize::Body, White);
        }
        circleMark((state.page == Page::Backup ? 560 : 340) + 10, y + 13, 8, Amber);
        text(state.page == Page::Backup ? 598 : 377, y, tr(state.language, TextId::Back), FontSize::Body, White);
        triangleMark(state.page == Page::Backup ? 790 : 540, y + 2, 18, Mint);
        text(state.page == Page::Backup ? 828 : 578, y, tr(state.language, TextId::Info), FontSize::Body, White);
    }
    const TextId footerStatus = state.page == Page::Backup ? TextId::OriginalUntouched : TextId::OfflineByDesign;
    text(Width - 120 - 470, 1023, tr(state.language, footerStatus), FontSize::Body, Muted, 470);
}

void Ui::home(const AppState& state) {
    constexpr TextId names[] = {TextId::BackupLabel, TextId::RestoreLabel, TextId::InstallerLabel, TextId::SettingsLabel};
    constexpr TextId descriptions[] = {
        TextId::BackupDesc, TextId::RestoreDesc, TextId::InstallerDesc, TextId::SettingsDesc
    };
    constexpr SDL_Color tileTop[] = {{47, 209, 163, 255}, {61, 139, 224, 255},
                                     {224, 164, 74, 255}, {90, 107, 130, 255}};
    constexpr SDL_Color tileBottom[] = {{15, 143, 116, 255}, {29, 90, 168, 255},
                                        {176, 109, 28, 255}, {52, 66, 90, 255}};
    int cursorX = 120;
    for (int i = 0; i < 4; ++i) {
        const bool selected = state.focus == i;
        const int width = selected ? 300 : 200;
        const int height = selected ? 300 : 200;
        const int y = 560 - height;
        if (selected) fill(cursorX - 8, y - 8, width + 16, height + 16, withAlpha({0, 0, 0, 255}, 120));
        gradientRect(cursorX, y, width, height, tileTop[i], tileBottom[i]);
        if (selected) {
            outline(cursorX - 4, y - 4, width + 8, height + 8, White);
            outline(cursorX - 3, y - 3, width + 6, height + 6, White);
        }
        tileIcon(i, cursorX + 24, y + 24, White, selected ? 84 : 56);
        text(cursorX + 24, y + height - (selected ? 70 : 56), tr(state.language, names[i]),
             selected ? FontSize::Heading : FontSize::Body, White, width - 42);
        cursorX += width + 14;
    }

    text(120, 600, pageTitle(menuPage(state.focus), state.language), FontSize::InfoTitle, White);
    text(120, 666, tr(state.language, descriptions[state.focus]), FontSize::Body, Muted, 1000);
    fill(120, 726, 170, 58, withAlpha(White, 245));
    text(160, 743, tr(state.language, TextId::OpenSection), FontSize::Body, Background);
    fill(290, 726, 210, 58, withAlpha(White, 26));
    outline(290, 726, 210, 58, withAlpha(White, 90));
    text(330, 743, tr(state.language, TextId::Info), FontSize::Body, White);
}

void Ui::section(const AppState& state) {
    if (state.page == Page::Backup) {
        text(120, 150, sectionLabel(state.page, state.language), FontSize::Body, Mint);
        text(120, 190, tr(state.language, TextId::BackupInstalledTitles), FontSize::Title, White);
        const auto selected = std::count_if(state.catalog.games.begin(), state.catalog.games.end(),
            [](const GameEntry& game) { return game.selected; });
        centeredText(1660, 184, std::to_string(selected) + " " + tr(state.language, TextId::SelectedWord),
                     FontSize::Summary, White);
        centeredText(1660, 234, tr(state.language, TextId::TotalSizeUnavailable), FontSize::Body, Muted);
        text(120, 278, tr(state.language, TextId::UsbStatusUnavailable), FontSize::Body, Muted);

        if (state.catalog.games.empty()) {
            centeredText(960, 510, tr(state.language, TextId::BackupNoTitles), FontSize::Heading, White);
            centeredText(960, 574, catalogStatus(state), FontSize::Body, Muted);
            return;
        }

        const std::size_t visibleRows = 6;
        const std::size_t firstIndex = state.focus >= static_cast<int>(visibleRows)
            ? static_cast<std::size_t>(state.focus) - visibleRows + 1 : 0;
        const std::size_t lastIndex = std::min(state.catalog.games.size(), firstIndex + visibleRows);
        constexpr SDL_Color coversTop[] = {{47, 209, 163, 255}, {61, 139, 224, 255},
                                            {224, 164, 74, 255}, {90, 107, 130, 255}};
        constexpr SDL_Color coversBottom[] = {{15, 143, 116, 255}, {29, 90, 168, 255},
                                               {176, 109, 28, 255}, {52, 66, 90, 255}};
        for (std::size_t i = firstIndex; i < lastIndex; ++i) {
            const int rowY = 330 + static_cast<int>(i - firstIndex) * 96;
            const bool focused = static_cast<int>(i) == state.focus;
            const auto& game = state.catalog.games[i];
            if (focused) {
                fill(120, rowY, 1680, 96, withAlpha(White, 31));
                fill(120, rowY, 6, 96, Mint);
            }
            if (game.selected) fill(146, rowY + 34, 28, 28, Mint);
            else outline(146, rowY + 34, 28, 28, withAlpha(White, 180));
            gradientRect(210, rowY + 12, 96, 72, coversTop[i % 4], coversBottom[i % 4]);

            text(336, rowY + 31, game.name, FontSize::Body, White, 620);
            text(1010, rowY + 35, game.titleId, FontSize::Body, Muted);
            text(1275, rowY + 35,
                 game.version.empty() ? tr(state.language, TextId::VersionUnavailable) : game.version,
                 FontSize::Body, Muted);
            if (!game.patchPath.empty()) text(1455, rowY + 35, tr(state.language, TextId::Patch), FontSize::Body, Blue);
            const char* packageType = !game.fpkgKnown ? tr(state.language, TextId::TypeUnknown) :
                (game.fpkg ? tr(state.language, TextId::FpkgType) : tr(state.language, TextId::RetailPkg));
            roundedTag(1590, rowY + 27, 180, packageType,
                       game.fpkgKnown && game.fpkg ? Mint : Amber, withAlpha(Background, 60));
            line(120, rowY + 95, 1800, rowY + 95, withAlpha(White, 35));
        }
        return;
    }

    const int x = 120;
    const int y = 150;
    text(x, y, sectionLabel(state.page, state.language), FontSize::Body, Mint);
    text(x, y + 40, pageTitle(state.page, state.language), FontSize::Title, White);
    const char* badge = tr(state.language, TextId::AdapterPending);
    roundedTag(1440, y + 25, 330, badge, Amber, withAlpha(Background, 120));
    fill(x, 300, 1680, 580, withAlpha(White, 14));
    line(x + 32, 485, 1780, 485, withAlpha(White, 45));

    if (state.page == Page::Restore) {
        text(x + 48, 360, tr(state.language, TextId::RestoreLine1), FontSize::InfoTitle, White);
        text(x + 48, 424, tr(state.language, TextId::RestoreLine2), FontSize::Body, Muted);
        text(x + 48, 530, tr(state.language, TextId::RestoreLine3), FontSize::Body, Muted);
    } else if (state.page == Page::Installer) {
        text(x + 48, 360, tr(state.language, TextId::InstallerLine1), FontSize::InfoTitle, White);
        text(x + 48, 424, tr(state.language, TextId::InstallerLine2), FontSize::Body, Muted);
        text(x + 48, 530, tr(state.language, TextId::InstallerLine3), FontSize::Body, Muted);
    }
    text(x + 48, 692, tr(state.language, TextId::CurrentState), FontSize::Small, Blue);
    text(x + 48, 738, tr(state.language, TextId::IdleNoOperation), FontSize::Body, White);
}

void Ui::settings(const AppState& state) {
    const int x = 112;
    const int y = 176;
    fill(x, y, 1696, 680, withAlpha(Panel, 175));
    outline(x, y, 1696, 680, withAlpha(Border, 180));
    text(x + 52, y + 42, sectionLabel(Page::Settings, state.language), FontSize::Body, Mint);
    text(x + 52, y + 95, pageTitle(Page::Settings, state.language), FontSize::Title, White);
    text(x + 52, y + 182, tr(state.language, TextId::SettingsDescription), FontSize::Body, Muted);

    constexpr TextId labels[] = {
        TextId::SettingSafeArea,
        TextId::SettingHints,
        TextId::SettingConfirm,
        TextId::SettingLanguage
    };
    const bool values[] = {state.showSafeArea, state.showButtonHints, state.crossConfirms};
    for (int i = 0; i < 4; ++i) {
        const int rowY = y + 238 + i * 94;
        const bool selected = state.focus == i;
        fill(x + 52, rowY, 1592, 78, selected ? withAlpha(PanelRaised, 220) : withAlpha(Background, 200));
        outline(x + 52, rowY, 1592, 78, selected ? Mint : Border);
        text(x + 82, rowY + 22, tr(state.language, labels[i]), FontSize::Body, selected ? White : Muted);
        const char* value = i == 3 ? languageName(state.language) :
            tr(state.language, values[i] ? TextId::On : TextId::Off);
        const SDL_Color valueColor = i == 3 || values[i] ? Mint : Muted;
        roundedTag(x + 1360, rowY + 18, 240, value, valueColor,
                   i == 3 || values[i] ? DarkMint : Panel);
    }

    text(x + 52, y + 610, tr(state.language, TextId::OfflineNotice), FontSize::Small, Blue);
}

void Ui::safeAreaOverlay() {
    outline(64, 64, Width - 128, Height - 128, withAlpha(Mint, 180));
    outline(96, 96, Width - 192, Height - 192, withAlpha(Blue, 150));
}

void Ui::helpOverlay(Language language) {
    fill(0, 0, Width, Height, withAlpha(Background, 220));
    fill(360, 260, 1200, 560, PanelRaised);
    outline(360, 260, 1200, 560, Mint);
    text(420, 316, tr(language, TextId::HelpTitle), FontSize::Title, White);
    line(420, 405, 1500, 405, Border);
    text(420, 450, tr(language, TextId::HelpMove), FontSize::Body, White);
    text(420, 508, tr(language, TextId::HelpConfirm), FontSize::Body, White);
    text(420, 566, tr(language, TextId::HelpBack), FontSize::Body, White);
    text(420, 624, tr(language, TextId::HelpToggle), FontSize::Body, White);
    text(420, 682, tr(language, TextId::HelpInfo), FontSize::Body, White);
    text(420, 756, tr(language, TextId::HelpSections), FontSize::Body, White);
}

void Ui::render(const AppState& state) {
    SDL_SetRenderDrawColor(renderer, 3, 10, 31, 255);
    SDL_RenderClear(renderer);
    sceneBackground();
    waves();
    header(state);
    if (state.page == Page::Home)
        home(state);
    else if (state.page == Page::Settings)
        settings(state);
    else
        section(state);
    footer(state);
    if (state.showSafeArea) safeAreaOverlay();
    if (state.showHelp) helpOverlay(state.language);
}
