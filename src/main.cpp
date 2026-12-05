#define SDL_MAIN_HANDLED

#include "app.h"
#include "catalog.h"
#include "log.h"
#include "operations.h"
#include "pad.h"
#include "platform.h"
#include "settings.h"
#include "storage.h"
#include "ui.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <future>
#include <vector>

namespace {
constexpr int CanvasWidth = 1920;
constexpr int CanvasHeight = 1080;
constexpr int StickDeadZone = 176;

void dispatchButton(AppState& app, Coordinator& ops, Button button) {
    if (button == Cross) {
        dispatch(app, ops, app.crossConfirms ? Action::Confirm : Action::Back);
        return;
    }
    if (button == Circle) {
        dispatch(app, ops, app.crossConfirms ? Action::Back : Action::Confirm);
        return;
    }
    switch (button) {
        case Up: dispatch(app, ops, Action::Up); break;
        case Down: dispatch(app, ops, Action::Down); break;
        case Left: dispatch(app, ops, Action::Left); break;
        case Right: dispatch(app, ops, Action::Right); break;
        case Square: dispatch(app, ops, Action::Toggle); break;
        case Triangle: dispatch(app, ops, Action::Options); break;
        case L1: dispatch(app, ops, Action::PreviousSection); break;
        case R1: dispatch(app, ops, Action::NextSection); break;
        default: break;
    }
}

void dispatchKey(AppState& app, Coordinator& ops, SDL_Keycode key) {
    switch (key) {
        case SDLK_UP: case SDLK_w: dispatch(app, ops, Action::Up); break;
        case SDLK_DOWN: case SDLK_s: dispatch(app, ops, Action::Down); break;
        case SDLK_LEFT: case SDLK_a: dispatch(app, ops, Action::Left); break;
        case SDLK_RIGHT: case SDLK_d: dispatch(app, ops, Action::Right); break;
        case SDLK_RETURN: case SDLK_SPACE: dispatch(app, ops, Action::Confirm); break;
        case SDLK_ESCAPE: case SDLK_BACKSPACE: dispatch(app, ops, Action::Back); break;
        case SDLK_x: dispatch(app, ops, Action::Toggle); break;
        case SDLK_t: dispatch(app, ops, Action::Options); break;
        case SDLK_F1: dispatch(app, ops, Action::Help); break;
        case SDLK_TAB: dispatch(app, ops, Action::NextSection); break;
        case SDLK_q: dispatch(app, ops, Action::Quit); break;
        default: break;
    }
}

bool initializeUi(SDL_Window*& window, SDL_Renderer*& renderer, Ui& ui) {
#ifdef PS4_BUILD
    SDL_DisplayMode mode{};
    const bool detected = SDL_GetCurrentDisplayMode(0, &mode) == 0 && mode.w > 0 && mode.h > 0;
    const int width = detected ? mode.w : CanvasWidth;
    const int height = detected ? mode.h : CanvasHeight;
    window = SDL_CreateWindow("PS4 FPKG Backup & Restore", 0, 0, width, height, 0);
    if (window) {
        SDL_Surface* surface = SDL_GetWindowSurface(window);
        renderer = surface ? SDL_CreateSoftwareRenderer(surface) : nullptr;
    }
    constexpr const char* fontPath = "/app0/assets/font.ttf";
#else
    window = SDL_CreateWindow("PS4 FPKG Backup & Restore", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              1280, 720, SDL_WINDOW_RESIZABLE);
    if (window) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    constexpr const char* fontPath = "assets/font.ttf";
#endif
    if (!window || !renderer) {
        appLog("UI creation failed: %s", SDL_GetError());
        return false;
    }
    if (!ui.load(renderer, fontPath) || SDL_RenderSetLogicalSize(renderer, CanvasWidth, CanvasHeight) < 0) {
        appLog("UI resources failed (%s): %s", fontPath, SDL_GetError());
        return false;
    }
    return true;
}

void processPad(AppState& app, Coordinator& ops, const PadState& current, std::uint32_t& previous,
                Uint32 now, Uint32& nextStickRepeat) {
    const std::uint32_t pressed = current.buttons & ~previous;
    for (int i = 0; i < ButtonCount; ++i)
        if (pressed & (1u << i)) dispatchButton(app, ops, static_cast<Button>(i));
    previous = current.buttons;

    if (SDL_TICKS_PASSED(now, nextStickRepeat)) {
        const int x = current.sticks[0].x;
        const int y = current.sticks[0].y;
        Action action = Action::Quit;
        if (x < 255 - StickDeadZone) action = Action::Left;
        else if (x > StickDeadZone) action = Action::Right;
        else if (y < 255 - StickDeadZone) action = Action::Up;
        else if (y > StickDeadZone) action = Action::Down;
        if (action != Action::Quit) {
            dispatch(app, ops, action);
            nextStickRepeat = now + 180;
        }
    }
}

#ifndef PS4_BUILD
// Development aid for the desktop build only: FPKG_DEMO_KEYS is a comma list of
// key names played one every few frames; FPKG_SCREENSHOT=<prefix> saves a BMP
// after each step (prefix-00.bmp, ...). Used to review layouts without a console.
struct DemoScript {
    std::vector<std::string> keys;
    std::string screenshot;
    std::size_t step = 0;
    int frames = 0;

    void load() {
        const char* keyList = std::getenv("FPKG_DEMO_KEYS");
        const char* prefix = std::getenv("FPKG_SCREENSHOT");
        if (prefix) screenshot = prefix;
        if (!keyList) return;
        std::string current;
        for (const char* p = keyList;; ++p) {
            if (*p == ',' || *p == '\0') {
                if (!current.empty()) keys.push_back(current);
                current.clear();
                if (*p == '\0') break;
            } else {
                current.push_back(*p);
            }
        }
    }
    bool active() const { return !keys.empty() || !screenshot.empty(); }
};

void saveScreenshot(SDL_Renderer* renderer, const std::string& path) {
    int width = 0, height = 0;
    SDL_GetRendererOutputSize(renderer, &width, &height);
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surface) return;
    if (SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_ARGB8888, surface->pixels, surface->pitch) == 0)
        SDL_SaveBMP(surface, path.c_str());
    SDL_FreeSurface(surface);
}
#endif

// Reacts to an operation that just finished: data on disk changed.
void afterOperation(AppState& app) {
    if (app.op.serial == app.handledSerial) return;
    app.handledSerial = app.op.serial;
    refreshStorage(app);
    if (app.op.kind == OpKind::Backup || app.op.kind == OpKind::Dump) app.restoreScanned = false;
    if (app.op.kind == OpKind::Install || app.op.kind == OpKind::Restore) {
        app.catalog = scanInstalledGames();
        if (app.focus >= static_cast<int>(app.catalog.games.size())) app.focus = 0;
    }
    if (app.page == Page::Restore && !app.restoreScanned) rescanRestore(app);
}

int run() {
    SDL_SetMainReady();
#ifdef PS4_BUILD
    constexpr Uint32 systems = SDL_INIT_VIDEO | SDL_INIT_TIMER;
#else
    constexpr Uint32 systems = SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER;
#endif
    if (SDL_Init(systems) < 0) {
        appLog("SDL initialization failed: %s", SDL_GetError());
        return 1;
    }
    if (TTF_Init() < 0) {
        appLog("SDL_ttf initialization failed: %s", TTF_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_ShowCursor(SDL_DISABLE);
    SDL_GameControllerEventState(SDL_ENABLE);

    int result = 0;
    {
        SDL_Window* window = nullptr;
        SDL_Renderer* renderer = nullptr;
        Ui ui;
        if (!initializeUi(window, renderer, ui)) {
            result = 1;
            ui.release();
            if (renderer) SDL_DestroyRenderer(renderer);
            if (window) SDL_DestroyWindow(window);
        } else {
            Pad pad;
            Coordinator ops;
            AppState app;
            app.settings = loadSettings();
            app.systemConfirm = platform::systemConfirmButton();
            applySettings(app);
            app.consoleAccess = platform::init(app.consoleAccessError);
            if (!app.consoleAccess) appLog("console access: %s", app.consoleAccessError.c_str());

            app.storage = scanStorage();
            // The installed-game scan reads every package header and the add-on
            // database; run it in the background so input works immediately.
            app.catalogLoading = true;
            std::future<CatalogSnapshot> catalogScan = std::async(std::launch::async, scanInstalledGames);

            std::uint32_t previousButtons = 0;
#ifndef PS4_BUILD
            DemoScript demo;
            demo.load();
#endif
            Uint32 nextStickRepeat = 0;
            Uint32 nextProgressRedraw = 0;
            Uint32 nextHeartbeat = 0;
            StorageWatcher watcher;
            watcher.start(app.storage.mountMask);
            while (app.running) {
                SDL_Event event;
                while (SDL_PollEvent(&event)) {
                    if (event.type == SDL_QUIT) {
#ifndef PS4_BUILD
                        app.running = false;
#endif
                    } else if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                        dispatchKey(app, ops, event.key.keysym.sym);
                    }
                }

                const Uint32 now = SDL_GetTicks();
                if (app.catalogLoading &&
                    catalogScan.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                    app.catalog = catalogScan.get();
                    app.catalogLoading = false;
                    app.redraw = true;
                    app.focus = app.page == Page::Backup ? 0 : app.focus;
                }
                app.op = ops.snapshot();
                const PadState controller = pad.read(now);
                if (controller.connected != app.controllerConnected) app.redraw = true;
                app.controllerConnected = controller.connected;
                processPad(app, ops, controller, previousButtons, now, nextStickRepeat);
                const bool wasActive = app.op.active;
                app.op = ops.snapshot();
                if (app.op.finished) {
                    if (app.op.serial != app.handledSerial) app.redraw = true;
                    afterOperation(app);
                }
                // Progress changes continuously; four updates a second is enough.
                if ((app.op.active || wasActive) && SDL_TICKS_PASSED(now, nextProgressRedraw)) {
                    app.redraw = true;
                    nextProgressRedraw = now + 250;
                }

                StorageSnapshot changed;
                if (watcher.take(changed)) {
                    applyStorage(app, std::move(changed));
                    app.restoreScanned = false;
                    if (app.page == Page::Restore && !app.op.active) rescanRestore(app);
                }
                if (app.settingsDirty) {
                    app.settingsDirty = false;
                    saveSettings(app.settings);
                }

                // Software rendering a full 1080p frame is expensive on the PS4, so
                // only draw when something changed (plus a slow heartbeat).
#ifndef PS4_BUILD
                if (demo.active()) app.redraw = true;
#endif
                if (!app.redraw && !SDL_TICKS_PASSED(now, nextHeartbeat)) {
                    SDL_Delay(8);
                    continue;
                }
                app.redraw = false;
                nextHeartbeat = now + 1000;
                ui.render(app);
#ifndef PS4_BUILD
                if (demo.active() && ++demo.frames % 12 == 0) {
                    if (!demo.screenshot.empty()) {
                        char suffix[16];
                        std::snprintf(suffix, sizeof(suffix), "-%02zu.bmp", demo.step);
                        saveScreenshot(renderer, demo.screenshot + suffix);
                    }
                    if (demo.step < demo.keys.size()) {
                        const std::string& key = demo.keys[demo.step];
                        const SDL_Keycode code = key.size() == 1 ? static_cast<SDL_Keycode>(key[0]) : SDL_GetKeyFromName(key.c_str());
                        dispatchKey(app, ops, code);
                        ++demo.step;
                    } else {
                        app.running = false;
                    }
                }
#endif
                SDL_RenderPresent(renderer);
#ifdef PS4_BUILD
                if (SDL_UpdateWindowSurface(window) < 0) {
                    appLog("Display update failed: %s", SDL_GetError());
                    result = 1;
                    break;
                }
#else
                SDL_Delay(8);
#endif
            }
            pad.stopOutputs();
            ui.release();
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
        }
    }
    TTF_Quit();
    SDL_Quit();
    return result;
}
}

int main(int, char**) {
    appLogOpen();
    appLog("startup");
    const int result = run();
    platform::shutdown();
    appLog("shutdown; result=%d", result);
    appLogClose();
    return result;
}
