#pragma once

#include "app.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <map>
#include <string>

class Ui {
public:
    ~Ui();
    bool load(SDL_Renderer* target, const char* fontPath);
    void render(const AppState& state);
    void release();

private:
    enum class FontSize { Small, Body, Heading, Title, InfoTitle, Brand, Summary };
    struct TextTexture {
        SDL_Texture* texture = nullptr;
        int width = 0;
        int height = 0;
    };

    SDL_Renderer* renderer = nullptr;
    SDL_Texture* backgroundTexture = nullptr;
    TTF_Font* fonts[7]{};
    std::map<std::string, TextTexture> textCache;

    void fill(int x, int y, int width, int height, SDL_Color color);
    void gradientRect(int x, int y, int width, int height, SDL_Color top, SDL_Color bottom);
    void sceneBackground();
    void waves();
    void outline(int x, int y, int width, int height, SDL_Color color);
    void line(int x1, int y1, int x2, int y2, SDL_Color color);
    void circleMark(int centerX, int centerY, int radius, SDL_Color color);
    void triangleMark(int x, int y, int size, SDL_Color color);
    void text(int x, int y, const std::string& value, FontSize size,
              SDL_Color color, int maxWidth = 0);
    void centeredText(int centerX, int y, const std::string& value,
                      FontSize size, SDL_Color color);
    void roundedTag(int x, int y, int width, const std::string& label,
                    SDL_Color foreground, SDL_Color background);
    void tileIcon(int index, int x, int y, SDL_Color color, int size = 48);
    void header(const AppState& state);
    void footer(const AppState& state);
    void home(const AppState& state);
    void section(const AppState& state);
    void settings(const AppState& state);
    void helpOverlay(Language language);
    void safeAreaOverlay();
    TextTexture* getText(const std::string& value, FontSize size, SDL_Color color);
};
