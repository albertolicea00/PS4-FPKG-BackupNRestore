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

const char* buttonName(Button button) {
    switch (button) {
        case Cross: return "Cross";
        case Circle: return "Circle";
        case Square: return "Square";
        case Triangle: return "Triangle";
        case Up: return "Up";
        case Down: return "Down";
        case Left: return "Left";
        case Right: return "Right";
        case L1: return "L1";
        case R1: return "R1";
        default: return "other";
    }
}

// Logs every five seconds how many frames were drawn, how long they took and
// how often the loop ran, to diagnose low frame rates on the console.
struct FrameStats {
    Uint32 windowStart = 0;
    unsigned loops = 0;
    unsigned drawn = 0;
    Uint32 totalMs = 0;
    Uint32 worstMs = 0;

    void loop(Uint32 now, const AppState& app) {
        ++loops;
        if (windowStart == 0) windowStart = now;
        if (now - windowStart < 5000) return;
        appLog("perf: %u frames drawn in %u ms (%.1f fps drawn), %u loop iterations, avg frame %.1f ms, worst %u ms, "
               "page=%d op_active=%d catalog_loading=%d", drawn, now - windowStart,
               drawn * 1000.0 / (now - windowStart), loops, drawn ? static_cast<double>(totalMs) / drawn : 0.0, worstMs,
               static_cast<int>(app.page), app.op.active ? 1 : 0, app.catalogLoading ? 1 : 0);
        windowStart = now;
        loops = drawn = totalMs = worstMs = 0;
    }
    void record(Uint32 ms) {
        ++drawn;
        totalMs += ms;
        if (ms > worstMs) worstMs = ms;
    }
};

// Mirrors the log to the backup destination USB (or the first writable one).
void updateLogMirror(const AppState& app) {
    const UsbDevice* device = backupDestination(app);
    if (!device) {
        if (!appLogMirrorTarget().empty()) {
            appLog("log: no writable USB, mirror stopped");
            appLogStopMirror();
        }
        return;
    }
    appLogMirrorTo(device->root);
}

void dispatchButton(AppState& app, Coordinator& ops, Button button) {
    appLog("pad: pressed %s (cross confirms=%d)", buttonName(button), app.crossConfirms ? 1 : 0);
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
    appLog("key: pressed %s", SDL_GetKeyName(key));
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
            appLog("pad: left stick x=%d y=%d", x, y);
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
    appLog("step: SDL_Init");
    if (SDL_Init(systems) < 0) {
        appLog("SDL initialization failed: %s", SDL_GetError());
        return 1;
    }
    appLog("step: SDL_Init ok, video driver %s", SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "none");
    if (TTF_Init() < 0) {
        appLog("SDL_ttf initialization failed: %s", TTF_GetError());
        SDL_Quit();
        return 1;
    }
    appLog("step: TTF_Init ok");
    SDL_ShowCursor(SDL_DISABLE);
    SDL_GameControllerEventState(SDL_ENABLE);

    int result = 0;
    {
        SDL_Window* window = nullptr;
        SDL_Renderer* renderer = nullptr;
        Ui ui;
        appLog("step: creating window, renderer and UI resources");
        if (!initializeUi(window, renderer, ui)) {
            result = 1;
            ui.release();
            if (renderer) SDL_DestroyRenderer(renderer);
            if (window) SDL_DestroyWindow(window);
        } else {
            appLog("step: UI ready; creating pad and loading settings");
            Pad pad;
            appLog("step: pad ready");
            Coordinator ops;
            AppState app;
            app.settings = loadSettings();
            appLog("settings: loaded from %s: safe_area=%d hints=%d confirm=%d language=%s destination=%d",
                   settingsPath().c_str(), app.settings.showSafeArea ? 1 : 0, app.settings.showButtonHints ? 1 : 0,
                   static_cast<int>(app.settings.confirm), languageName(app.settings.language), app.settings.destinationUsb);
            app.systemConfirm = platform::systemConfirmButton();
            applySettings(app);
            appLog("step: platform::init (loads the jailbreak module)");
            app.consoleAccess = platform::init(app.consoleAccessError);
            appLog("step: platform::init done, console access=%d", app.consoleAccess ? 1 : 0);
            if (!app.consoleAccess) appLog("console access: %s", app.consoleAccessError.c_str());
            appLog("step: logSystemInfo");
            platform::logSystemInfo();
            appLog("step: scanStorage");
            app.storage = scanStorage();
            appLog("step: scanStorage done; starting the catalog scan thread");
            // The installed-game scan reads every package header and the add-on
            // database; run it in the background so input works immediately.
            app.catalogLoading = true;
            std::future<CatalogSnapshot> catalogScan = std::async(std::launch::async, [] {
                appLogSetThreadName("catalog");
                return scanInstalledGames();
            });
            updateLogMirror(app);

            std::uint32_t previousButtons = 0;
#ifndef PS4_BUILD
            DemoScript demo;
            demo.load();
#endif
            Uint32 nextStickRepeat = 0;
            Uint32 nextProgressRedraw = 0;
            Uint32 nextHeartbeat = 0;
            FrameStats frames;
            StorageWatcher watcher;
            appLog("step: starting the USB watcher");
            watcher.start(app.storage.mountMask);
            appLog("step: entering the main loop");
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
                frames.loop(now, app);
                if (app.catalogLoading &&
                    catalogScan.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                    app.catalog = catalogScan.get();
                    app.catalogLoading = false;
                    appLog("catalog: background scan delivered %zu titles", app.catalog.games.size());
                    app.redraw = true;
                    app.focus = app.page == Page::Backup ? 0 : app.focus;
                }
                app.op = ops.snapshot();
                const PadState controller = pad.read(now);
                if (controller.connected != app.controllerConnected) {
                    app.redraw = true;
                    appLog("pad: controller %s", controller.connected ? "connected" : "disconnected");
                }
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
                    updateLogMirror(app);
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
                const Uint32 frameStart = SDL_GetTicks();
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
                frames.record(SDL_GetTicks() - frameStart);
#else
                frames.record(SDL_GetTicks() - frameStart);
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

#ifdef PS4_BUILD
#include <csignal>
namespace {
// Records where a fatal signal happened. The context words are dumped raw (FreeBSD amd64
// layout: signal mask, then registers; word 22 should be rip and word 25 rsp), followed by the
// top of the stack, so the faulting function can be found offline with the ELF symbols.
void crashAppend(char*& p, const char* text) {
    while (*text) *p++ = *text++;
}
void crashHex(char*& p, unsigned long long value) {
    static const char digits[] = "0123456789abcdef";
    *p++ = '0';
    *p++ = 'x';
    for (int shift = 60; shift >= 0; shift -= 4) *p++ = digits[(value >> shift) & 15];
}
void crashWrite(const char* data, long size) {
    const int fd = appLogFd.load();
    if (fd >= 0) {
        const ssize_t written = write(fd, data, static_cast<size_t>(size));
        (void)written;
    }
}
void crashHandler(int signal, siginfo_t* info, void* context) {
    static char buffer[2048];
    char* p = buffer;
    crashAppend(p, "CRASH signal ");
    crashHex(p, static_cast<unsigned long long>(signal));
    crashAppend(p, " fault_addr ");
    crashHex(p, reinterpret_cast<unsigned long long>(info ? info->si_addr : nullptr));
    crashAppend(p, " handler_addr ");
    crashHex(p, reinterpret_cast<unsigned long long>(&crashHandler));
    const auto* words = static_cast<const unsigned long long*>(context);
    crashAppend(p, "\nCRASH ctx:");
    for (int i = 2; i < 28; ++i) {
        crashAppend(p, " ");
        crashHex(p, words[i]);
    }
    crashAppend(p, "\n");
    crashWrite(buffer, p - buffer);
    // The stack is read last: a bad stack pointer would fault again and end the process.
    const unsigned long long rsp = words[25];
    p = buffer;
    crashAppend(p, "CRASH stack ");
    crashHex(p, rsp);
    crashAppend(p, ":");
    crashWrite(buffer, p - buffer);
    if ((rsp & 7) == 0 && rsp > 0x100000) {
        p = buffer;
        const auto* stack = reinterpret_cast<const unsigned long long*>(rsp);
        for (int i = 0; i < 48; ++i) {
            crashAppend(p, " ");
            crashHex(p, stack[i]);
        }
        crashAppend(p, "\n");
        crashWrite(buffer, p - buffer);
    }
    std::signal(signal, SIG_DFL);  // returning re-runs the fault, which now ends the process as before
}
void installCrashHandler() {
    struct sigaction action{};
    action.__sa_handler.__sa_sigaction = crashHandler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_SIGINFO;
    for (const int signal : {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT}) sigaction(signal, &action, nullptr);
}
}
#endif

int main(int, char**) {
    appLogOpen();
#ifdef PS4_BUILD
    installCrashHandler();
    appLog("crash handler installed");
#endif
#ifndef APP_VERSION
#define APP_VERSION "dev"
#endif
    appLog("startup: PS4 FPKG Backup & Restore %s, built %s %s, %s build", APP_VERSION, __DATE__, __TIME__,
#ifdef PS4_BUILD
           "PS4"
#else
           "desktop"
#endif
    );
    const int result = run();
    appLog("main loop ended, result=%d", result);
    platform::shutdown();
    appLog("shutdown; result=%d; leaving through the system launcher", result);
    appLogClose();
    platform::exitToSystem();
    return result;
}
