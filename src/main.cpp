#define SDL_MAIN_HANDLED

#include "app.h"
#include "catalog.h"
#include "log.h"
#include "pad.h"
#include "ui.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <cstdint>

namespace {
constexpr int CanvasWidth = 1920;
constexpr int CanvasHeight = 1080;
constexpr int StickDeadZone = 176;

void dispatchButton(AppState& app, const PadState& pad, Button button) {
    if (button == Cross) {
        dispatch(app, app.crossConfirms ? Action::Confirm : Action::Back);
        return;
    }
    if (button == Circle) {
        dispatch(app, app.crossConfirms ? Action::Back : Action::Confirm);
        return;
    }
    switch (button) {
        case Up: dispatch(app, Action::Up); break;
        case Down: dispatch(app, Action::Down); break;
        case Left: dispatch(app, Action::Left); break;
        case Right: dispatch(app, Action::Right); break;
        case Square: dispatch(app, Action::Toggle); break;
        case Triangle: dispatch(app, Action::Help); break;
        case L1: dispatch(app, Action::PreviousSection); break;
        case R1: dispatch(app, Action::NextSection); break;
        default: break;
    }
    (void)pad;
}

void dispatchKey(AppState& app, SDL_Keycode key) {
    switch (key) {
        case SDLK_UP: case SDLK_w: dispatch(app, Action::Up); break;
        case SDLK_DOWN: case SDLK_s: dispatch(app, Action::Down); break;
        case SDLK_LEFT: case SDLK_a: dispatch(app, Action::Left); break;
        case SDLK_RIGHT: case SDLK_d: dispatch(app, Action::Right); break;
        case SDLK_RETURN: case SDLK_SPACE: dispatch(app, Action::Confirm); break;
        case SDLK_ESCAPE: case SDLK_BACKSPACE: dispatch(app, Action::Back); break;
        case SDLK_x: dispatch(app, Action::Toggle); break;
        case SDLK_t: case SDLK_F1: dispatch(app, Action::Help); break;
        case SDLK_TAB: dispatch(app, Action::NextSection); break;
        case SDLK_q: dispatch(app, Action::Quit); break;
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
    window = SDL_CreateWindow("PS4 FPKG Backup & Restore",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              1280, 720, SDL_WINDOW_RESIZABLE);
    if (window) {
        renderer = SDL_CreateRenderer(window, -1,
                                      SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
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

void processPad(AppState& app, const PadState& current, std::uint32_t& previous,
                Uint32 now, Uint32& nextStickRepeat) {
    const std::uint32_t pressed = current.buttons & ~previous;
    for (int i = 0; i < ButtonCount; ++i) {
        if (pressed & (1u << i)) dispatchButton(app, current, static_cast<Button>(i));
    }
    previous = current.buttons;

    if (SDL_TICKS_PASSED(now, nextStickRepeat)) {
        const int x = current.sticks[0].x;
        const int y = current.sticks[0].y;
        if (x < 255 - StickDeadZone) {
            dispatch(app, Action::Left);
            nextStickRepeat = now + 180;
        } else if (x > StickDeadZone) {
            dispatch(app, Action::Right);
            nextStickRepeat = now + 180;
        } else if (y < 255 - StickDeadZone) {
            dispatch(app, Action::Up);
            nextStickRepeat = now + 180;
        } else if (y > StickDeadZone) {
            dispatch(app, Action::Down);
            nextStickRepeat = now + 180;
        }
    }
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
            AppState app;
            app.catalog = scanInstalledGames();
            appLog("catalog scan: %s; titles=%zu", app.catalog.status.c_str(), app.catalog.games.size());
            std::uint32_t previousButtons = 0;
            Uint32 nextStickRepeat = 0;
            while (app.running) {
                SDL_Event event;
                while (SDL_PollEvent(&event)) {
                    if (event.type == SDL_QUIT) {
#ifndef PS4_BUILD
                        app.running = false;
#endif
                    } else if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                        dispatchKey(app, event.key.keysym.sym);
                    }
                }

                const Uint32 now = SDL_GetTicks();
                const PadState controller = pad.read(now);
                app.controllerConnected = controller.connected;
                processPad(app, controller, previousButtons, now, nextStickRepeat);

                ui.render(app);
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
    appLog("shutdown; result=%d", result);
    appLogClose();
    return result;
}
