#include "ui.h"

#include "fs.h"
#include "help_content.h"
#include "log.h"
#include "platform.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <vector>

#include "../third_party/stb/stb_image.h"

namespace {
constexpr int Width = 1920;
constexpr int Height = 1080;
constexpr int Left = 120;
constexpr int Right = 1800;
constexpr SDL_Color Background{6, 26, 61, 255};
constexpr SDL_Color Panel{8, 33, 72, 255};
constexpr SDL_Color PanelRaised{17, 64, 119, 255};
constexpr SDL_Color Border{48, 92, 145, 255};
constexpr SDL_Color White{240, 246, 250, 255};
constexpr SDL_Color Muted{165, 185, 205, 255};
constexpr SDL_Color Mint{127, 224, 192, 255};
constexpr SDL_Color MintSolid{47, 209, 163, 255};
constexpr SDL_Color Blue{159, 208, 255, 255};
constexpr SDL_Color Amber{255, 208, 138, 255};
constexpr SDL_Color Rose{255, 143, 163, 255};
constexpr SDL_Color Pink{255, 159, 216, 255};
constexpr SDL_Color DarkMint{16, 56, 51, 255};
constexpr SDL_Color TileTop[] = {{47, 209, 163, 255}, {61, 139, 224, 255}, {224, 164, 74, 255}, {90, 107, 130, 255}};
constexpr SDL_Color TileBottom[] = {{15, 143, 116, 255}, {29, 90, 168, 255}, {176, 109, 28, 255}, {52, 66, 90, 255}};

SDL_Color withAlpha(SDL_Color color, Uint8 alpha) {
    color.a = alpha;
    return color;
}

Page menuPage(int index) {
    switch (index) {
        case 0: return Page::Backup;
        case 1: return Page::Restore;
        case 2: return Page::Installer;
        default: return Page::Settings;
    }
}

const char* pageTitle(Page page, Language language) {
    switch (page) {
        case Page::Backup: return tr(language, TextId::PageBackupTitle);
        case Page::Restore: return tr(language, TextId::PageRestoreTitle);
        case Page::Installer: return tr(language, TextId::PageInstallerTitle);
        case Page::Settings: return tr(language, TextId::PageSettingsTitle);
        case Page::Home: return tr(language, TextId::PageHomeTitle);
        case Page::Info: return tr(language, TextId::Info);
    }
    return "";
}

std::string upper(const char* value) {
    std::string result(value);
    for (std::size_t i = 0; i < result.size(); ++i) {
        const auto c = static_cast<unsigned char>(result[i]);
        if (c >= 'a' && c <= 'z') {
            result[i] = static_cast<char>(c - 'a' + 'A');
        } else if (c == 0xC3 && i + 1 < result.size()) {
            // UTF-8 Latin-1 letters à..þ (except ÷) map to À..Þ by clearing 0x20.
            const auto next = static_cast<unsigned char>(result[i + 1]);
            if (next >= 0xA0 && next <= 0xBE && next != 0xB7) result[i + 1] = static_cast<char>(next - 0x20);
            ++i;
        }
    }
    return result;
}

std::string duration(std::uint64_t seconds) {
    char buffer[32];
    if (seconds >= 3600)
        std::snprintf(buffer, sizeof(buffer), "%lluh %02llum", static_cast<unsigned long long>(seconds / 3600),
                      static_cast<unsigned long long>(seconds % 3600 / 60));
    else
        std::snprintf(buffer, sizeof(buffer), "%llum %02llus", static_cast<unsigned long long>(seconds / 60),
                      static_cast<unsigned long long>(seconds % 60));
    return buffer;
}

SDL_Color stateColor(ItemState state) {
    switch (state) {
        case ItemState::Queued: return Muted;
        case ItemState::Running: return Blue;
        case ItemState::Done: return Mint;
        case ItemState::Skipped: return Amber;
        case ItemState::Failed: return Rose;
    }
    return Muted;
}

TextId stateText(ItemState state) {
    switch (state) {
        case ItemState::Queued: return TextId::StQueued;
        case ItemState::Running: return TextId::StRunning;
        case ItemState::Done: return TextId::StDone;
        case ItemState::Skipped: return TextId::StSkipped;
        case ItemState::Failed: return TextId::StFailed;
    }
    return TextId::StQueued;
}

// Messages with a {0} placeholder take the detail as their value; others show it after a separator.
std::string itemMessage(Language language, TextId message, const std::string& detail) {
    const char* pattern = tr(language, message);
    if (std::string(pattern).find("{0}") != std::string::npos) return format(pattern, {detail});
    return detail.empty() ? pattern : std::string(pattern) + " · " + detail;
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
    const float y0 = 720.0f;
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

// First visible row so that the focused row stays on screen.
int firstRow(int focus, int visible, int total) {
    if (total <= visible) return 0;
    return std::clamp(focus - visible / 2, 0, total - visible);
}
}

Ui::~Ui() {
    release();
}

void Ui::release() {
    for (auto& entry : textCache)
        if (entry.second.texture) SDL_DestroyTexture(entry.second.texture);
    textCache.clear();
    for (auto& entry : iconCache)
        if (entry.second) SDL_DestroyTexture(entry.second);
    iconCache.clear();
    if (backgroundTexture) SDL_DestroyTexture(backgroundTexture);
    backgroundTexture = nullptr;
    for (auto*& font : fonts) {
        if (font) TTF_CloseFont(font);
        font = nullptr;
    }
    renderer = nullptr;
}

bool Ui::load(SDL_Renderer* target, const char* fontPath) {
    renderer = target;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const int sizes[] = {18, 22, 34, 56, 44, 26, 40};
    for (int i = 0; i < 7; ++i) {
        fonts[i] = TTF_OpenFont(fontPath, sizes[i]);
        if (!fonts[i]) return false;
        if (i == static_cast<int>(FontSize::Heading)) TTF_SetFontStyle(fonts[i], TTF_STYLE_BOLD);
    }

    SDL_Surface* background = SDL_CreateRGBSurfaceWithFormat(0, Width, Height, 32, SDL_PIXELFORMAT_RGBA32);
    if (!background) return false;
    if (SDL_MUSTLOCK(background) && SDL_LockSurface(background) < 0) {
        SDL_FreeSurface(background);
        return false;
    }
    auto* pixels = static_cast<Uint32*>(background->pixels);
    const int stride = background->pitch / static_cast<int>(sizeof(Uint32));
    std::vector<float> waveEdges(Width);
    for (int x = 0; x < Width; ++x) waveEdges[static_cast<std::size_t>(x)] = waveFillEdge(static_cast<float>(x));
    for (int y = 0; y < Height; ++y) {
        const float py = (static_cast<float>(y) + 0.5f) / Height;
        const float radiusY = (py - 0.10f) / 0.90f;
        for (int x = 0; x < Width; ++x) {
            const float px = (static_cast<float>(x) + 0.5f) / Width;
            const float radiusX = (px - 0.70f) / 1.20f;
            const float radius = std::sqrt(radiusX * radiusX + radiusY * radiusY);
            constexpr float stops[] = {0.0f, 0.32f, 0.62f, 1.0f};
            constexpr SDL_Color colors[] = {{42, 111, 196, 255}, {21, 74, 147, 255}, {11, 44, 99, 255}, {6, 26, 61, 255}};
            int stop = 0;
            while (stop < 2 && radius > stops[stop + 1]) ++stop;
            const float amount = std::clamp((radius - stops[stop]) / (stops[stop + 1] - stops[stop]), 0.0f, 1.0f);
            auto channel = [amount](Uint8 first, Uint8 second) {
                return static_cast<int>(first + (static_cast<float>(second) - first) * amount);
            };
            int red = channel(colors[stop].r, colors[stop + 1].r);
            int green = channel(colors[stop].g, colors[stop + 1].g);
            int blue = channel(colors[stop].b, colors[stop + 1].b);
            if (static_cast<float>(y) >= waveEdges[static_cast<std::size_t>(x)]) {
                red += (255 - red) * 3 / 100;
                green += (255 - green) * 3 / 100;
                blue += (255 - blue) * 3 / 100;
            }
            pixels[y * stride + x] = SDL_MapRGBA(background->format, static_cast<Uint8>(red),
                                                 static_cast<Uint8>(green), static_cast<Uint8>(blue), 255);
        }
    }
    if (SDL_MUSTLOCK(background)) SDL_UnlockSurface(background);
    backgroundTexture = SDL_CreateTextureFromSurface(renderer, background);
    SDL_FreeSurface(background);
    if (!backgroundTexture) return false;
    SDL_SetTextureBlendMode(backgroundTexture, SDL_BLENDMODE_NONE);
    return true;
}

// ----------------------------------------------------------- Primitives ---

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
             {blend(top.r, bottom.r), blend(top.g, bottom.g), blend(top.b, bottom.b), blend(top.a, bottom.a)});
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
        const Point p[] = {{-50, 720 + offset}, {300, 620 + offset}, {700, 840 + offset}, {1100, 720 + offset},
                           {1500, 600 + offset}, {1800, 560 + offset}, {1980, 650 + offset}};
        std::vector<SDL_Point> points;
        points.reserve(121);
        for (int i = 0; i <= 120; ++i) {
            const bool second = i > 60;
            const float t = second ? static_cast<float>(i - 60) / 60.0f : static_cast<float>(i) / 60.0f;
            const int start = second ? 3 : 0;
            points.push_back({static_cast<int>(cubic(p[start].x, p[start+1].x, p[start+2].x, p[start+3].x, t)),
                              static_cast<int>(cubic(p[start].y, p[start+1].y, p[start+2].y, p[start+3].y, t))});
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
        points[static_cast<std::size_t>(i)] = {centerX + static_cast<int>(std::lround(std::cos(angle) * radius)),
                                               centerY + static_cast<int>(std::lround(std::sin(angle) * radius))};
    }
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderDrawLines(renderer, points.data(), static_cast<int>(points.size()));
}

void Ui::triangleMark(int x, int y, int size, SDL_Color color) {
    line(x + size / 2, y, x + size, y + size, color);
    line(x + size, y + size, x, y + size, color);
    line(x, y + size, x + size / 2, y, color);
}

void Ui::glyph(Glyph kind, int x, int y) {
    switch (kind) {
        // Solid strokes (3 px) so the shapes survive scaling on 720p outputs.
        case Glyph::Cross:
            for (int i = 0; i <= 17; ++i) {
                fill(x + i, y + i, 3, 3, Blue);
                fill(x + 17 - i, y + i, 3, 3, Blue);
            }
            break;
        case Glyph::Circle:
            for (int r = 8; r <= 10; ++r) circleMark(x + 10, y + 10, r, Rose);
            break;
        case Glyph::Square:
            for (int b = 0; b < 3; ++b) outline(x + b, y + b, 20 - 2 * b, 20 - 2 * b, Pink);
            break;
        case Glyph::Triangle:
            for (int i = 0; i < 3; ++i) triangleMark(x + i, y + i, 20 - 2 * i, Mint);
            fill(x, y + 18, 21, 3, Mint);
            for (int row = 0; row <= 18; ++row) {
                const int half = row / 2;
                fill(x + 10 - half, y + row, 2, 1, Mint);
                fill(x + 9 + half, y + row, 2, 1, Mint);
            }
            break;
    }
}

Ui::TextTexture* Ui::getText(const std::string& value, FontSize size, SDL_Color color) {
    if (value.empty()) return nullptr;
    const std::string key = std::to_string(static_cast<int>(size)) + ":" + std::to_string(color.r) + ":" +
        std::to_string(color.g) + ":" + std::to_string(color.b) + ":" + std::to_string(color.a) + ":" + value;
    auto found = textCache.find(key);
    if (found != textCache.end()) return &found->second;
    if (textCache.size() > 1500) {
        for (auto& entry : textCache)
            if (entry.second.texture) SDL_DestroyTexture(entry.second.texture);
        textCache.clear();
    }
    SDL_Surface* surface = TTF_RenderUTF8_Blended(fonts[static_cast<int>(size)], value.c_str(), color);
    if (!surface) return nullptr;
    TextTexture rendered;
    rendered.texture = SDL_CreateTextureFromSurface(renderer, surface);
    rendered.width = surface->w;
    rendered.height = surface->h;
    SDL_FreeSurface(surface);
    if (!rendered.texture) return nullptr;
    if (color.a != 255) SDL_SetTextureAlphaMod(rendered.texture, color.a);
    return &textCache.emplace(key, rendered).first->second;
}

int Ui::textWidth(const std::string& value, FontSize size) {
    TextTexture* label = getText(value, size, White);
    return label ? label->width : 0;
}

void Ui::text(int x, int y, const std::string& value, FontSize size, SDL_Color color, int maxWidth) {
    TextTexture* label = getText(value, size, color);
    if (!label) return;
    SDL_Rect source{0, 0, label->width, label->height};
    SDL_Rect destination{x, y, label->width, label->height};
    if (maxWidth > 0 && label->width > maxWidth) {
        // Clip instead of squeezing, and fade the last pixels to show the cut.
        source.w = destination.w = maxWidth;
    }
    SDL_RenderCopy(renderer, label->texture, &source, &destination);
}

void Ui::rightText(int right, int y, const std::string& value, FontSize size, SDL_Color color) {
    text(right - textWidth(value, size), y, value, size, color);
}

void Ui::centeredText(int centerX, int y, const std::string& value, FontSize size, SDL_Color color) {
    text(centerX - textWidth(value, size) / 2, y, value, size, color);
}

int Ui::paragraph(int x, int y, int width, const std::string& value, FontSize size, SDL_Color color, int lineHeight) {
    std::string current;
    std::size_t start = 0;
    while (start <= value.size()) {
        std::size_t end = value.find(' ', start);
        if (end == std::string::npos) end = value.size();
        const std::string word = value.substr(start, end - start);
        const std::string candidate = current.empty() ? word : current + " " + word;
        if (!current.empty() && textWidth(candidate, size) > width) {
            text(x, y, current, size, color, width);
            y += lineHeight;
            current = word;
        } else {
            current = candidate;
        }
        start = end + 1;
    }
    if (!current.empty()) {
        text(x, y, current, size, color, width);
        y += lineHeight;
    }
    return y;
}

void Ui::tag(int x, int y, int width, const std::string& label, SDL_Color foreground, SDL_Color background) {
    fill(x, y, width, 36, background);
    text(x + 12, y + 7, label, FontSize::Small, foreground, width - 20);
}

void Ui::progressBar(int x, int y, int width, int height, int percent) {
    fill(x, y, width, height, withAlpha(White, 30));
    const int filled = width * std::clamp(percent, 0, 100) / 100;
    gradientRect(x, y, filled, height, TileTop[0], TileBottom[0]);
}

void Ui::tileIcon(int index, int x, int y, SDL_Color color, int size) {
    const float scale = static_cast<float>(size) / 48.0f;
    const auto at = [scale](int value) { return static_cast<int>(std::lround(value * scale)); };
    const auto drawLine = [this, x, y, &at, color](int x1, int y1, int x2, int y2) {
        line(x + at(x1), y + at(y1), x + at(x2), y + at(y2), color);
    };
    if (index == 0) {
        drawLine(24, 0, 24, 42); drawLine(8, 27, 24, 43); drawLine(40, 27, 24, 43);
        drawLine(3, 54, 45, 54); drawLine(3, 54, 3, 48); drawLine(45, 54, 45, 48);
    } else if (index == 1) {
        drawLine(24, 43, 24, 2); drawLine(8, 18, 24, 2); drawLine(40, 18, 24, 2);
        drawLine(3, 54, 45, 54); drawLine(3, 54, 3, 48); drawLine(45, 54, 45, 48);
    } else if (index == 2) {
        outline(x + at(6), y + at(12), at(38), at(32), color);
        drawLine(6, 21, 25, 32); drawLine(44, 21, 25, 32); drawLine(25, 32, 25, 44); drawLine(25, 32, 25, 12);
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
            drawLine(24 + static_cast<int>(std::cos(angle) * 24), 28 + static_cast<int>(std::sin(angle) * 24),
                     24 + static_cast<int>(std::cos(angle) * 30), 28 + static_cast<int>(std::sin(angle) * 30));
        }
    }
}

bool Ui::icon(const std::string& path, int x, int y, int size) {
    if (path.empty()) return false;
    auto found = iconCache.find(path);
    if (found == iconCache.end()) {
        SDL_Texture* texture = nullptr;
        platform::JailbreakScope privileged;
        std::ifstream file(path, std::ios::binary);
        std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        int width = 0, height = 0, channels = 0;
        if (!bytes.empty() && bytes.size() < 8 * 1024 * 1024) {
            unsigned char* pixels = stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()),
                                                          &width, &height, &channels, 4);
            if (pixels) {
                SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormatFrom(pixels, width, height, 32, width * 4,
                                                                          SDL_PIXELFORMAT_RGBA32);
                if (surface) {
                    texture = SDL_CreateTextureFromSurface(renderer, surface);
                    SDL_FreeSurface(surface);
                }
                stbi_image_free(pixels);
            }
        }
        appLog("ui: icon %s bytes=%zu decoded=%dx%d texture=%s%s%s", path.c_str(), bytes.size(), width, height,
               texture ? "ok" : "FAILED", texture ? "" : " reason=", texture ? "" : (stbi_failure_reason() ? stbi_failure_reason() : "?"));
        found = iconCache.emplace(path, texture).first;
    }
    if (!found->second) return false;
    const SDL_Rect destination{x, y, size, size};
    SDL_RenderCopy(renderer, found->second, nullptr, &destination);
    return true;
}

void Ui::coverPlaceholder(int index, int x, int y, int width, int height) {
    gradientRect(x, y, width, height, TileTop[index % 4], TileBottom[index % 4]);
}

void Ui::scrollIndicator(int x, int y, int height, int first, int visible, int total) {
    if (total <= visible) return;
    fill(x, y, 4, height, withAlpha(White, 30));
    const int thumb = std::max(24, height * visible / total);
    const int offset = (height - thumb) * first / std::max(1, total - visible);
    fill(x, y + offset, 4, thumb, Mint);
}

// ---------------------------------------------------------------- Shell ---

void Ui::header(const AppState& state) {
    const Language language = state.settings.language;
    const SDL_Color status = state.controllerConnected ? MintSolid : Amber;
    if (state.controllerConnected) {
        for (int y = -7; y <= 7; ++y) {
            const int halfWidth = static_cast<int>(std::sqrt(49 - y * y));
            fill(131 - halfWidth, 48 + y, halfWidth * 2 + 1, 1, status);
        }
    } else {
        circleMark(131, 48, 8, status);
    }
    text(152, 36, tr(language, state.controllerConnected ? TextId::ControllerReady : TextId::ConnectController),
         FontSize::Body, withAlpha(White, 220));
    const UsbDevice* destination = backupDestination(state);
    const int usbX = 152 + textWidth(tr(language, TextId::ConnectController), FontSize::Body) + 40;
    if (destination && destination->capacity.known) {
        text(usbX, 36, format(tr(language, TextId::UsbFreeHeader), {fs::formatBytes(destination->capacity.freeBytes)}),
             FontSize::Body, withAlpha(White, 220));
    } else {
        circleMark(usbX + 9, 48, 8, Blue);
        text(usbX + 28, 36, state.storage.devices.empty() ? tr(language, TextId::NoUsbHeader) : tr(language, TextId::Offline),
             FontSize::Body, withAlpha(White, 220));
    }
    rightText(Right, 33, "FPKG Backup & Restore", FontSize::Brand, White);
}

void Ui::footerHints(const AppState& state, const std::vector<Hint>& hints, const std::string& status) {
    fill(0, 996, Width, 84, withAlpha({3, 14, 36, 255}, 90));
    if (state.settings.showButtonHints) {
        int x = Left;
        for (const auto& hint : hints) {
            glyph(hint.glyph, x, 1029);
            text(x + 32, 1024, hint.label, FontSize::Body, withAlpha(White, 220));
            x += 32 + textWidth(hint.label, FontSize::Body) + 48;
        }
    }
    if (!status.empty()) rightText(Right, 1024, status, FontSize::Body, withAlpha(White, 155));
}

void Ui::footer(const AppState& state) {
    const Language language = state.settings.language;
    const Glyph confirm = state.crossConfirms ? Glyph::Cross : Glyph::Circle;
    const Glyph back = state.crossConfirms ? Glyph::Circle : Glyph::Cross;
    std::vector<Hint> hints;
    // Credit line; intentionally not translated. The version comes from sce_sys/metadata.mk.
#ifndef APP_VERSION
#define APP_VERSION "dev"
#endif
    std::string status = "FPKG Backup & Restore v" APP_VERSION " by @albertolicea00";

    if (state.dialog.kind != DialogKind::None) {
        hints = {{confirm, tr(language, TextId::DlgOk)}, {back, tr(language, TextId::Back)}};
    } else if (state.menu.open) {
        hints = {{confirm, tr(language, TextId::Select)}, {back, tr(language, TextId::Back)}};
    } else if (state.op.active) {
        hints = {{Glyph::Triangle, tr(language, TextId::Options)}};
    } else if (state.op.finished) {
        hints = {{confirm, tr(language, TextId::DlgOk)}};
    } else {
        switch (state.page) {
            case Page::Home:
                if (state.homeButtons)
                    hints = {{confirm, tr(language, TextId::Select)}, {back, tr(language, TextId::Back)},
                             {Glyph::Triangle, tr(language, TextId::Options)}};
                else
                    hints = {{confirm, tr(language, TextId::Select)}, {Glyph::Triangle, tr(language, TextId::Options)}};
                break;
            case Page::Backup:
                hints = {{confirm, tr(language, TextId::CopyToUsb)}, {Glyph::Square, tr(language, TextId::Toggle)},
                         {back, tr(language, TextId::Back)}, {Glyph::Triangle, tr(language, TextId::Options)}};
                status = tr(language, TextId::OriginalUntouched);
                break;
            case Page::Restore:
                hints = {{confirm, tr(language, TextId::RestoreAction)}, {back, tr(language, TextId::Back)},
                         {Glyph::Triangle, tr(language, TextId::Options)}};
                break;
            case Page::Installer: {
                const auto& browser = state.browser;
                const bool onFile = browser.device >= 0 && !browser.entries.empty() &&
                                    !browser.entries[static_cast<std::size_t>(browser.focus)].directory;
                hints = {{confirm, tr(language, onFile ? TextId::InstallAction : TextId::OpenAction)}};
                if (browser.device >= 0) hints.push_back({Glyph::Square, tr(language, TextId::Toggle)});
                hints.push_back({back, tr(language, TextId::Back)});
                hints.push_back({Glyph::Triangle, tr(language, TextId::Options)});
                break;
            }
            case Page::Info:
                hints = {{back, tr(language, TextId::Back)}, {Glyph::Triangle, tr(language, TextId::Options)}};
                break;
            case Page::Settings:
                hints = {{confirm, tr(language, TextId::Select)}, {back, tr(language, TextId::Back)}};
                break;
        }
    }
    footerHints(state, hints, status);
}

void Ui::pageHeading(const AppState& state, const char* label, const char* title) {
    (void)state;
    text(Left, 150, upper(label), FontSize::Body, Mint);
    text(Left, 182, title, FontSize::Title, White, 1180);
}

// ----------------------------------------------------------------- Home ---

void Ui::home(const AppState& state) {
    const Language language = state.settings.language;
    constexpr TextId names[] = {TextId::BackupLabel, TextId::RestoreLabel, TextId::InstallerLabel, TextId::SettingsLabel};
    constexpr TextId descriptions[] = {TextId::BackupDesc, TextId::RestoreDesc, TextId::InstallerDesc, TextId::SettingsDesc};
    int cursorX = Left;
    for (int i = 0; i < 4; ++i) {
        const bool selected = state.focus == i;
        const int size = selected ? 300 : 200;
        const int y = 560 - size;
        if (selected) fill(cursorX - 8, y - 8, size + 16, size + 16, withAlpha({0, 0, 0, 255}, 110));
        gradientRect(cursorX, y, size, size, TileTop[i], TileBottom[i]);
        if (selected)
            for (int b = 1; b <= 4; ++b) outline(cursorX - b, y - b, size + 2 * b, size + 2 * b, White);
        tileIcon(i, cursorX + (selected ? 28 : 22), y + (selected ? 28 : 22), White, selected ? 84 : 56);
        text(cursorX + (selected ? 28 : 22), y + size - (selected ? 72 : 52), tr(language, names[i]),
             selected ? FontSize::Heading : FontSize::Body, White, size - 40);
        cursorX += size + 14;
    }
    text(Left, 600, pageTitle(menuPage(state.focus), language), FontSize::InfoTitle, White);
    paragraph(Left, 664, 1000, tr(language, descriptions[state.focus]), FontSize::Body, withAlpha(White, 185), 32);
    // Start / Information: selectable once a tile is chosen. While the focus is
    // on the tiles they are drawn dimmed.
    const char* labels[] = {tr(language, TextId::OpenSection), tr(language, TextId::Info)};
    int buttonX = Left;
    for (int i = 0; i < 2; ++i) {
        const int width = std::max(i == 0 ? 190 : 250, textWidth(labels[i], FontSize::Body) + 80);
        const bool focused = state.homeButtons && state.homeButton == i;
        if (focused) {
            fill(buttonX, 760, width, 58, withAlpha(White, 242));
            for (int b = 1; b <= 3; ++b) outline(buttonX - b, 760 - b, width + 2 * b, 58 + 2 * b, White);
            centeredText(buttonX + width / 2, 777, labels[i], FontSize::Body, Background);
        } else {
            fill(buttonX, 760, width, 58, withAlpha(White, state.homeButtons ? 40 : 24));
            centeredText(buttonX + width / 2, 777, labels[i], FontSize::Body, withAlpha(White, state.homeButtons ? 230 : 150));
        }
        buttonX += width + 16;
    }
    if (!state.consoleAccess)
        text(Left, 850, format(tr(language, TextId::JailbreakFailed), {state.consoleAccessError}), FontSize::Small, Amber, 1600);
}

// --------------------------------------------------------------- Backup ---

void Ui::backup(const AppState& state) {
    const Language language = state.settings.language;
    pageHeading(state, tr(language, TextId::BackupLabel), tr(language, TextId::BackupInstalledTitles));

    std::size_t marked = 0;
    std::uint64_t bytes = 0;
    for (const auto& game : state.catalog.games) {
        if (!game.selected) continue;
        ++marked;
        bytes += game.totalSize();
    }
    rightText(Right, 178, std::to_string(marked) + " " + tr(language, TextId::SelectedWord), FontSize::Summary, White);
    rightText(Right, 232, marked ? format(tr(language, TextId::TotalSizeFmt), {fs::formatBytes(bytes)})
                                 : std::string(tr(language, TextId::NothingSelected)),
              FontSize::Body, withAlpha(White, 200));

    const UsbDevice* destination = backupDestination(state);
    if (destination)
        text(Left, 266, format(tr(language, TextId::DestinationFmt),
             {std::to_string(destination->index), fs::formatBytes(destination->capacity.freeBytes)}), FontSize::Body, Muted);
    else
        text(Left, 266, tr(language, TextId::NoDestination), FontSize::Body, Amber);

    const auto& games = state.catalog.games;
    if (state.catalogLoading) {
        centeredText(960, 520, tr(language, TextId::ScanningGames), FontSize::Heading, White);
        return;
    }
    if (games.empty()) {
        centeredText(960, 500, tr(language, TextId::BackupNoTitles), FontSize::Heading, White);
        const std::string reason = !state.consoleAccess
            ? format(tr(language, TextId::JailbreakFailed), {state.consoleAccessError})
            : std::string(tr(language, state.catalog.accessible ? TextId::CatalogScanComplete : TextId::CatalogAccessFail));
        centeredText(960, 560, reason, FontSize::Body, Muted);
        return;
    }

    constexpr int Top = 320;
    constexpr int RowHeight = 96;
    constexpr int Visible = 7;
    const int total = static_cast<int>(games.size());
    const int first = firstRow(state.focus, Visible, total);
    for (int i = first; i < std::min(total, first + Visible); ++i) {
        const auto& game = games[static_cast<std::size_t>(i)];
        const int y = Top + (i - first) * RowHeight;
        const bool focused = i == state.focus;
        if (focused) {
            fill(Left, y, Right - Left, RowHeight, withAlpha(White, 36));
            fill(Left, y, 6, RowHeight, MintSolid);
        } else {
            line(Left, y + RowHeight - 1, Right, y + RowHeight - 1, withAlpha(White, 31));
        }
        if (game.selected) fill(Left + 24, y + 34, 28, 28, MintSolid);
        else {
            outline(Left + 24, y + 34, 28, 28, withAlpha(White, 153));
            outline(Left + 25, y + 35, 26, 26, withAlpha(White, 153));
        }
        if (!icon(game.iconPath, Left + 94, y + 12, 72)) coverPlaceholder(i, Left + 82, y + 12, 96, 72);

        text(Left + 214, y + 18, game.name, FontSize::Body, White, 760);
        std::string details = fs::formatBytes(game.totalSize());
        if (!game.patchPath.empty())
            details += "  ·  " + std::string(tr(language, TextId::Patch)) + (game.patchVersion.empty() ? "" : " " + game.patchVersion);
        if (!game.dlc.empty()) details += "  ·  " + format(tr(language, TextId::DlcCount), {std::to_string(game.dlc.size())});
        text(Left + 214, y + 54, details, FontSize::Small, Muted, 760);

        text(1010, y + 35, game.titleId, FontSize::Body, Muted);
        text(1240, y + 35, game.version.empty() ? tr(language, TextId::VersionUnavailable) : "v" + game.version,
             FontSize::Body, Muted);
        const bool fpkg = game.fpkgKnown && game.fpkg;
        const char* type = !game.fpkgKnown ? tr(language, TextId::TypeUnknown)
                                           : tr(language, game.fpkg ? TextId::FpkgType : TextId::RetailPkg);
        tag(1500, y + 30, 150, type, fpkg ? Mint : Amber, fpkg ? withAlpha(MintSolid, 51) : withAlpha({224, 164, 74, 255}, 56));
    }
    scrollIndicator(Right + 12, Top, Visible * RowHeight, first, Visible, total);
}

// -------------------------------------------------------------- Restore ---

void Ui::restore(const AppState& state) {
    const Language language = state.settings.language;
    pageHeading(state, tr(language, TextId::RestoreLabel), tr(language, TextId::PageRestoreTitle));
    const auto& groups = state.restore.groups;
    if (state.storage.devices.empty()) {
        centeredText(960, 500, tr(language, TextId::NoUsbHeader), FontSize::Heading, White);
        centeredText(960, 560, tr(language, TextId::RestoreConnectUsb), FontSize::Body, Muted);
        return;
    }
    rightText(Right, 190, format(tr(language, TextId::RestoreFoundFmt), {std::to_string(groups.size())}), FontSize::Summary, White);
    if (groups.empty()) {
        centeredText(960, 500, tr(language, TextId::RestoreNoBackups), FontSize::Heading, White);
        centeredText(960, 560, tr(language, TextId::RestoreConnectUsb), FontSize::Body, Muted);
        return;
    }

    constexpr int Top = 300;
    constexpr int RowHeight = 88;
    constexpr int Visible = 7;
    constexpr int ListRight = 1060;
    const int total = static_cast<int>(groups.size());
    const int first = firstRow(state.restoreFocus, Visible, total);
    for (int i = first; i < std::min(total, first + Visible); ++i) {
        const auto& group = groups[static_cast<std::size_t>(i)];
        const int y = Top + (i - first) * RowHeight;
        const bool focused = i == state.restoreFocus;
        if (focused) {
            fill(Left, y, ListRight - Left, RowHeight, withAlpha(White, 36));
            fill(Left, y, 6, RowHeight, MintSolid);
        } else {
            line(Left, y + RowHeight - 1, ListRight, y + RowHeight - 1, withAlpha(White, 31));
        }
        coverPlaceholder(i + 1, Left + 24, y + 14, 80, 60);
        text(Left + 128, y + 14, group.title, FontSize::Body, White, ListRight - Left - 150);
        text(Left + 128, y + 50, group.titleId + "  ·  " + std::to_string(group.packages.size()) + " PKG  ·  " +
             fs::formatBytes(group.planBytes), FontSize::Small, Muted, ListRight - Left - 150);
    }
    scrollIndicator(ListRight + 8, Top, Visible * RowHeight, first, Visible, total);

    const BackupGroup& group = groups[static_cast<std::size_t>(state.restoreFocus)];
    const int panelX = ListRight + 40;
    fill(panelX, Top, Right - panelX, 640, withAlpha(Panel, 170));
    text(panelX + 32, Top + 26, upper(tr(language, TextId::RestorePlanTitle)), FontSize::Small, Mint);
    int y = Top + 64;
    if (!group.hasBase) {
        text(panelX + 32, y, tr(language, TextId::RestoreNoBase), FontSize::Body, Amber, Right - panelX - 64);
        y += 44;
    }
    int step = 1;
    for (const auto& package : group.plan) {
        if (y > Top + 560) break;
        text(panelX + 32, y, std::to_string(step++) + ".", FontSize::Body, Muted);
        tag(panelX + 72, y - 4, 110, pkgKindName(package.kind), package.kind == PkgKind::App ? Mint : Blue,
            withAlpha(Background, 140));
        const std::string version = package.appVersion.empty() ? std::string{} : "  v" + package.appVersion;
        text(panelX + 200, y, (package.kind == PkgKind::AddOn && !package.title.empty() ? package.title
                                                                                         : fs::baseName(package.path)) + version,
             FontSize::Body, White, Right - panelX - 240);
        y += 46;
    }
    for (const auto& note : group.notes) {
        if (y > Top + 600) break;
        TextId id = TextId::NoteNotPartOfGame;
        if (note.kind == NoteKind::OlderPatch) id = TextId::NoteOlderPatch;
        else if (note.kind == NoteKind::DuplicateBase) id = TextId::NoteDuplicateBase;
        else if (note.kind == NoteKind::Unreadable) id = TextId::NoteUnreadable;
        text(panelX + 32, y, format(tr(language, id), {note.subject}), FontSize::Small, Amber, Right - panelX - 64);
        y += 32;
    }
}

// ------------------------------------------------------------ Installer ---

void Ui::installer(AppState& state) {
    const Language language = state.settings.language;
    pageHeading(state, tr(language, TextId::InstallerLabel), tr(language, TextId::PageInstallerTitle));
    const Browser& browser = state.browser;
    constexpr int Top = 300;
    constexpr int RowHeight = 72;
    constexpr int Visible = 9;
    constexpr int ListRight = 1150;

    if (browser.device < 0) {
        const auto& devices = state.storage.devices;
        text(Left, 266, tr(language, TextId::InstallerDevices), FontSize::Body, Muted);
        if (devices.empty()) {
            centeredText(960, 520, tr(language, TextId::InstallerNoUsb), FontSize::Heading, White);
            return;
        }
        for (int i = 0; i < static_cast<int>(devices.size()); ++i) {
            const auto& device = devices[static_cast<std::size_t>(i)];
            const int y = Top + i * RowHeight;
            if (i == browser.focus) {
                fill(Left, y, ListRight - Left, RowHeight, withAlpha(White, 36));
                fill(Left, y, 6, RowHeight, MintSolid);
            }
            text(Left + 28, y + 22, "/mnt/usb" + std::to_string(device.index), FontSize::Body, White);
            const std::string capacity = device.capacity.known
                ? format(tr(language, TextId::StorageDeviceFmt), {std::to_string(device.index),
                         fs::formatBytes(device.capacity.freeBytes), fs::formatBytes(device.capacity.totalBytes)})
                : format(tr(language, TextId::DestinationUsbFmt), {std::to_string(device.index)});
            text(Left + 260, y + 24, capacity, FontSize::Small, Muted, ListRight - Left - 280);
        }
        return;
    }

    text(Left, 266, browser.path, FontSize::Body, Muted, 1100);
    if (!browser.marked.empty()) {
        std::uint64_t bytes = 0;
        for (const auto& path : browser.marked) {
            // No disk access per frame: sizes come from the folder listing or the metadata cache.
            const auto entry = std::find_if(browser.entries.begin(), browser.entries.end(),
                [&](const BrowserEntry& item) { return item.path == path; });
            if (entry != browser.entries.end()) bytes += entry->size;
            else if (const auto meta = browser.meta.find(path); meta != browser.meta.end() && meta->second.ok)
                bytes += meta->second.info.fileSize;
        }
        rightText(Right, 190, format(tr(language, TextId::SelectedPkgFmt), {std::to_string(browser.marked.size()),
                  fs::formatBytes(bytes)}), FontSize::Body, White);
    }
    if (browser.entries.empty()) {
        centeredText(640, 520, tr(language, TextId::InstallerEmpty), FontSize::Body, White);
        return;
    }
    const int total = static_cast<int>(browser.entries.size());
    const int first = firstRow(browser.focus, Visible, total);
    for (int i = first; i < std::min(total, first + Visible); ++i) {
        const auto& entry = browser.entries[static_cast<std::size_t>(i)];
        const int y = Top + (i - first) * RowHeight;
        const bool focused = i == browser.focus;
        if (focused) {
            fill(Left, y, ListRight - Left, RowHeight, withAlpha(White, 36));
            fill(Left, y, 6, RowHeight, MintSolid);
        } else {
            line(Left, y + RowHeight - 1, ListRight, y + RowHeight - 1, withAlpha(White, 25));
        }
        if (entry.directory) {
            outline(Left + 26, y + 24, 30, 24, Blue);
            fill(Left + 26, y + 20, 14, 5, Blue);
            text(Left + 76, y + 22, entry.name == ".." ? tr(language, TextId::ParentFolder) : entry.name,
                 FontSize::Body, White, ListRight - Left - 100);
        } else {
            if (browser.marked.count(entry.path)) fill(Left + 26, y + 22, 28, 28, MintSolid);
            else outline(Left + 26, y + 22, 28, 28, withAlpha(White, 153));
            text(Left + 76, y + 22, entry.name, FontSize::Body, White, ListRight - Left - 260);
            rightText(ListRight - 24, y + 24, fs::formatBytes(entry.size), FontSize::Small, Muted);
        }
    }
    scrollIndicator(ListRight + 8, Top, Visible * RowHeight, first, Visible, total);

    const BrowserEntry& focused = browser.entries[static_cast<std::size_t>(browser.focus)];
    if (focused.directory) return;
    const PkgMetaCache& meta = browserMeta(state, focused.path);
    const int panelX = ListRight + 40;
    fill(panelX, Top, Right - panelX, Visible * RowHeight, withAlpha(Panel, 170));
    text(panelX + 32, Top + 26, upper(tr(language, TextId::MetaPackage)), FontSize::Small, Mint);
    if (!meta.ok) {
        paragraph(panelX + 32, Top + 70, Right - panelX - 64, tr(language, TextId::MetaUnreadable), FontSize::Body, Amber, 32);
        paragraph(panelX + 32, Top + 150, Right - panelX - 64, meta.error, FontSize::Small, Muted, 28);
        return;
    }
    const PkgInfo& info = meta.info;
    int y = Top + 70;
    y = paragraph(panelX + 32, y, Right - panelX - 64, info.title.empty() ? info.titleId : info.title,
                  FontSize::Heading, White, 44) + 16;
    const std::pair<TextId, std::string> rows[] = {
        {TextId::MetaTitleId, info.titleId},
        {TextId::MetaType, std::string(pkgKindName(info.kind)) + (info.category.empty() ? "" : " (" + info.category + ")") +
                           (info.fpkg ? "  ·  FPKG" : "")},
        {TextId::MetaVersion, info.appVersion.empty() ? "-" : info.appVersion},
        {TextId::MetaSize, fs::formatBytes(info.fileSize)},
        {TextId::MetaContentId, info.contentId},
    };
    for (const auto& row : rows) {
        text(panelX + 32, y, tr(language, row.first), FontSize::Small, Muted);
        text(panelX + 32, y + 26, row.second, FontSize::Body, White, Right - panelX - 64);
        y += 70;
    }
}

// ------------------------------------------------------------- Settings ---

void Ui::settings(const AppState& state) {
    const Language language = state.settings.language;
    pageHeading(state, tr(language, TextId::SettingsLabel), tr(language, TextId::PageSettingsTitle));
    text(Left, 266, tr(language, TextId::SettingsDescription), FontSize::Body, Muted);

    const Settings& s = state.settings;
    const TextId labels[] = {TextId::SettingSafeArea, TextId::SettingHints, TextId::SettingConfirm,
                             TextId::SettingLanguage, TextId::SettingDestination};
    std::string values[5];
    values[0] = tr(language, s.showSafeArea ? TextId::On : TextId::Off);
    values[1] = tr(language, s.showButtonHints ? TextId::On : TextId::Off);
    values[2] = tr(language, s.confirm == ConfirmMode::Cross ? TextId::ConfirmCross :
                             s.confirm == ConfirmMode::Circle ? TextId::ConfirmCircle : TextId::ConfirmSystem);
    if (s.confirm == ConfirmMode::System)
        values[2] += std::string(" (") + tr(language, state.crossConfirms ? TextId::ConfirmCross : TextId::ConfirmCircle) + ")";
    values[3] = languageName(language);
    values[4] = s.destinationUsb < 0 ? tr(language, TextId::DestinationAuto)
                                     : format(tr(language, TextId::DestinationUsbFmt), {std::to_string(s.destinationUsb)});
    for (int i = 0; i < 5; ++i) {
        const int y = 320 + i * 84;
        const bool focused = state.focus == i;
        if (focused) {
            fill(Left, y, Right - Left, 72, withAlpha(White, 36));
            fill(Left, y, 6, 72, MintSolid);
        } else {
            line(Left, y + 71, Right, y + 71, withAlpha(White, 31));
        }
        text(Left + 32, y + 22, tr(language, labels[i]), FontSize::Body, focused ? White : withAlpha(White, 200));
        const int tagWidth = std::max(220, textWidth(values[i], FontSize::Small) + 60);
        if (focused) {
            text(Right - tagWidth - 64, y + 20, "<", FontSize::Body, Mint);
            text(Right - 40, y + 20, ">", FontSize::Body, Mint);
        }
        tag(Right - tagWidth - 40, y + 18, tagWidth, values[i], Mint, DarkMint);
    }

    int y = 760;
    text(Left, y, upper(tr(language, TextId::StorageTitle)), FontSize::Small, Mint);
    y += 34;
    if (state.storage.devices.empty()) {
        text(Left, y, tr(language, TextId::NoUsbHeader), FontSize::Body, Muted);
        y += 34;
    }
    for (const auto& device : state.storage.devices) {
        const std::string line = !device.writable
            ? format(tr(language, TextId::StorageReadOnly), {std::to_string(device.index)})
            : format(tr(language, TextId::StorageDeviceFmt), {std::to_string(device.index),
                     fs::formatBytes(device.capacity.freeBytes), fs::formatBytes(device.capacity.totalBytes)});
        text(Left, y, line, FontSize::Body, device.writable ? White : Amber);
        y += 34;
        if (y > 930) break;
    }
    text(Left, 950, tr(language, TextId::OfflineNotice), FontSize::Small, Blue);
}

// ------------------------------------------------------------- Overlays ---

void Ui::menu(const AppState& state) {
    const Language language = state.settings.language;
    const int count = static_cast<int>(state.menu.items.size());
    const int width = 640;
    const int height = 110 + count * 64;
    const int x = Right - width;
    const int y = std::max(140, 560 - height / 2);
    fill(0, 0, Width, Height, withAlpha(Background, 120));
    fill(x, y, width, height, withAlpha(PanelRaised, 245));
    outline(x, y, width, height, withAlpha(Border, 220));
    text(x + 36, y + 30, upper(tr(language, TextId::MenuTitle)), FontSize::Small, Mint);
    for (int i = 0; i < count; ++i) {
        const int rowY = y + 74 + i * 64;
        if (i == state.menu.focus) {
            fill(x + 16, rowY, width - 32, 56, withAlpha(White, 40));
            fill(x + 16, rowY, 6, 56, MintSolid);
        }
        text(x + 44, rowY + 15, tr(language, state.menu.items[static_cast<std::size_t>(i)].label), FontSize::Body, White, width - 80);
    }
}

void Ui::dialog(const AppState& state) {
    const Language language = state.settings.language;
    const Dialog& d = state.dialog;
    constexpr int W = 1100;
    constexpr int X = (Width - W) / 2;
    fill(0, 0, Width, Height, withAlpha(Background, 170));
    const int y = 280;
    fill(X, y, W, 480, withAlpha(PanelRaised, 250));
    outline(X, y, W, 480, Mint);
    int textY = paragraph(X + 56, y + 48, W - 112, d.title, FontSize::InfoTitle, White, 54);
    paragraph(X + 56, textY + 18, W - 112, d.body, FontSize::Body, withAlpha(White, 215), 34);

    const bool single = d.kind == DialogKind::Info;
    const int buttonY = y + 480 - 100;
    const std::string first = tr(language, single ? TextId::DlgOk : TextId::DlgContinue);
    const int firstWidth = std::max(200, textWidth(first, FontSize::Body) + 80);
    const bool firstFocused = single || d.focus == 0;
    fill(X + 56, buttonY, firstWidth, 58, firstFocused ? withAlpha(White, 242) : withAlpha(White, 31));
    centeredText(X + 56 + firstWidth / 2, buttonY + 17, first, FontSize::Body, firstFocused ? Background : White);
    if (!single) {
        const std::string second = tr(language, TextId::DlgCancel);
        const int secondWidth = std::max(200, textWidth(second, FontSize::Body) + 80);
        const bool focused = d.focus == 1;
        fill(X + 56 + firstWidth + 16, buttonY, secondWidth, 58, focused ? withAlpha(White, 242) : withAlpha(White, 31));
        centeredText(X + 56 + firstWidth + 16 + secondWidth / 2, buttonY + 17, second, FontSize::Body,
                     focused ? Background : White);
    }
}

void Ui::operation(const AppState& state) {
    const Language language = state.settings.language;
    const OpSnapshot& op = state.op;
    constexpr int W = 1320;
    constexpr int X = (Width - W) / 2;
    constexpr int Y = 150;
    constexpr int H = 790;
    fill(0, 0, Width, Height, withAlpha(Background, 190));
    fill(X, Y, W, H, withAlpha(Panel, 250));
    outline(X, Y, W, H, withAlpha(Border, 220));

    TextId title = TextId::OpBackup;
    if (op.kind == OpKind::Dump) title = TextId::OpDump;
    else if (op.kind == OpKind::Install) title = TextId::OpInstall;
    else if (op.kind == OpKind::Restore) title = TextId::OpRestore;
    text(X + 56, Y + 40, upper(tr(language, title)), FontSize::Small, Mint);

    const int failed = op.count(ItemState::Failed);
    std::string heading = op.game;
    if (op.finished)
        heading = tr(language, op.cancelled ? TextId::OpCancelled : failed ? TextId::OpFinishedErrors : TextId::OpFinished);
    text(X + 56, Y + 74, heading, FontSize::InfoTitle, White, W - 112);

    int y = Y + 150;
    if (op.active) {
        text(X + 56, y, std::string(tr(language, TextId::OpPackage)) + ": " + op.package, FontSize::Body, withAlpha(White, 220), W - 112);
        y += 38;
        text(X + 56, y, itemMessage(language, op.status, op.statusDetail), FontSize::Body, Blue, W - 112);
        y += 50;
        progressBar(X + 56, y, W - 112, 18, op.percentKnown ? op.percent : 0);
        y += 34;
        std::string stats;
        if (op.percentKnown) stats = std::to_string(op.percent) + "%";
        if (op.bytesKnown)
            stats += (stats.empty() ? "" : "  ·  ") +
                     format(tr(language, TextId::OpTransferred), {fs::formatBytes(op.bytesDone), fs::formatBytes(op.bytesTotal)});
        if (op.speedKnown)
            stats += "  ·  " + format(tr(language, TextId::OpSpeed), {fs::formatBytes(static_cast<std::uint64_t>(op.bytesPerSecond))});
        if (op.etaKnown) stats += "  ·  " + format(tr(language, TextId::OpTimeLeft), {duration(op.etaSeconds)});
        text(X + 56, y, stats, FontSize::Body, White, W - 112);
        y += 40;
        if (op.items.size() > 1 && op.currentItem >= 0)
            text(X + 56, y, format(tr(language, TextId::OpItemOf), {std::to_string(op.currentItem + 1),
                 std::to_string(op.items.size())}), FontSize::Small, Muted);
        if (op.cancelRequested) text(X + 500, y, tr(language, TextId::CancelPending), FontSize::Small, Amber);
        y += 44;
    } else {
        text(X + 56, y, format(tr(language, TextId::OpSummary), {std::to_string(op.count(ItemState::Done)),
             std::to_string(op.count(ItemState::Skipped)), std::to_string(failed)}), FontSize::Body, withAlpha(White, 220));
        y += 60;
    }

    line(X + 56, y, X + W - 56, y, withAlpha(White, 40));
    y += 16;
    const int rowHeight = 58;
    const int visible = std::max(1, (Y + H - 70 - y) / rowHeight);
    const int total = static_cast<int>(op.items.size());
    const int first = firstRow(std::max(0, op.currentItem), visible, total);
    for (int i = first; i < std::min(total, first + visible); ++i) {
        const OpItem& item = op.items[static_cast<std::size_t>(i)];
        const int rowY = y + (i - first) * rowHeight;
        tag(X + 56, rowY + 6, 190, tr(language, stateText(item.state)), stateColor(item.state), withAlpha(Background, 150));
        text(X + 270, rowY + 4, item.label, FontSize::Body, White, 520);
        if (item.state != ItemState::Queued)
            text(X + 810, rowY + 8, itemMessage(language, item.message, item.detail), FontSize::Small,
                 stateColor(item.state), W - 870);
    }
    if (op.finished) centeredText(Width / 2, Y + H - 52, tr(language, TextId::PressToClose), FontSize::Body, Muted);
}

int Ui::paragraphHeight(int width, const std::string& value, FontSize size, int lineHeight) {
    int lines = 0;
    std::string current;
    std::size_t start = 0;
    while (start <= value.size()) {
        std::size_t end = value.find(' ', start);
        if (end == std::string::npos) end = value.size();
        const std::string word = value.substr(start, end - start);
        const std::string candidate = current.empty() ? word : current + " " + word;
        if (!current.empty() && textWidth(candidate, size) > width) {
            ++lines;
            current = word;
        } else {
            current = candidate;
        }
        start = end + 1;
    }
    if (!current.empty()) ++lines;
    return lines * lineHeight;
}

void Ui::information(AppState& state) {
    const Language language = state.settings.language;
    constexpr TextId sectionLabels[] = {TextId::BackupLabel, TextId::RestoreLabel, TextId::InstallerLabel, TextId::SettingsLabel};
    const int section = std::clamp(state.infoSection, 0, 3);
    text(Left, 150, upper(tr(language, TextId::Info)) + "  ·  " + upper(tr(language, sectionLabels[section])),
         FontSize::Body, Mint);
    text(Left, 182, pageTitle(menuPage(section), language), FontSize::Title, White, Right - Left);
    text(Left, 266, tr(language, TextId::InfoScrollHint), FontSize::Small, Muted, Right - Left);

    constexpr int Top = 310;
    constexpr int Bottom = 970;
    constexpr int Width = Right - Left - 40;
    constexpr int HeadingGap = 26;
    constexpr int ParagraphGap = 18;
    constexpr int LineHeight = 34;
    const auto& blocks = infoContent(section, language);

    // Measure first so scrolling stops at the end of the text.
    int contentHeight = 0;
    for (const auto& block : blocks) {
        contentHeight += block.heading ? HeadingGap + 46 : paragraphHeight(Width, block.text, FontSize::Body, LineHeight) + ParagraphGap;
    }
    const int viewport = Bottom - Top;
    const int maxScroll = std::max(0, contentHeight - viewport);
    state.infoScroll = std::clamp(state.infoScroll, 0, maxScroll);

    fill(Left - 20, Top - 10, Right - Left + 40, viewport + 20, withAlpha(Panel, 150));
    const SDL_Rect clip{Left - 20, Top, Right - Left + 40, viewport};
    SDL_RenderSetClipRect(renderer, &clip);
    int y = Top - state.infoScroll;
    for (const auto& block : blocks) {
        if (block.heading) {
            y += HeadingGap;
            if (y + 46 > Top && y < Bottom) text(Left, y, block.text, FontSize::Heading, Mint, Width);
            y += 46;
        } else {
            const int height = paragraphHeight(Width, block.text, FontSize::Body, LineHeight);
            if (y + height > Top && y < Bottom) paragraph(Left, y, Width, block.text, FontSize::Body, withAlpha(White, 225), LineHeight);
            y += height + ParagraphGap;
        }
    }
    SDL_RenderSetClipRect(renderer, nullptr);
    if (maxScroll > 0) {
        fill(Right + 12, Top, 4, viewport, withAlpha(White, 30));
        const int thumb = std::max(40, viewport * viewport / contentHeight);
        fill(Right + 12, Top + (viewport - thumb) * state.infoScroll / maxScroll, 4, thumb, Mint);
    }
}

void Ui::safeAreaOverlay() {
    outline(64, 64, Width - 128, Height - 128, withAlpha(MintSolid, 180));
    outline(96, 96, Width - 192, Height - 192, withAlpha(Blue, 150));
}

void Ui::helpOverlay(const AppState& state) {
    const Language language = state.settings.language;
    fill(0, 0, Width, Height, withAlpha(Background, 220));
    fill(360, 230, 1200, 600, PanelRaised);
    outline(360, 230, 1200, 600, Mint);
    text(420, 280, tr(language, TextId::HelpTitle), FontSize::Title, White);
    line(420, 370, 1500, 370, Border);
    const TextId lines[] = {TextId::HelpMove, TextId::HelpConfirm, TextId::HelpBack, TextId::HelpToggle,
                            TextId::HelpInfo, TextId::HelpSections};
    int y = 404;
    for (const TextId id : lines) {
        text(420, y, tr(language, id), FontSize::Body, White);
        y += 56;
    }
    text(420, y + 10, tr(language, TextId::BackupVsDump), FontSize::Small, Muted, 1080);
    text(420, y + 40, tr(language, TextId::DumpNote), FontSize::Small, Muted, 1080);
}

void Ui::render(AppState& state) {
    SDL_SetRenderDrawColor(renderer, 3, 10, 31, 255);
    SDL_RenderClear(renderer);
    sceneBackground();
    waves();
    header(state);
    switch (state.page) {
        case Page::Home: home(state); break;
        case Page::Backup: backup(state); break;
        case Page::Restore: restore(state); break;
        case Page::Installer: installer(state); break;
        case Page::Settings: settings(state); break;
        case Page::Info: information(state); break;
    }
    if (state.op.active || state.op.finished) operation(state);
    if (state.menu.open) menu(state);
    if (state.dialog.kind != DialogKind::None) dialog(state);
    footer(state);
    if (state.settings.showSafeArea) safeAreaOverlay();
    if (state.showHelp) helpOverlay(state);
}
