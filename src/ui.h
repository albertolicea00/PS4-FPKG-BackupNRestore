#pragma once

#include "app.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <map>
#include <string>
#include <vector>

class Ui {
public:
    ~Ui();
    bool load(SDL_Renderer* target, const char* fontPath);
    void render(AppState& state);
    void release();

private:
    enum class FontSize { Small, Body, Heading, Title, InfoTitle, Brand, Summary };
    enum class Glyph { Cross, Circle, Square, Triangle };
    struct TextTexture {
        SDL_Texture* texture = nullptr;
        int width = 0;
        int height = 0;
    };
    struct Hint {
        Glyph glyph;
        std::string label;
    };

    SDL_Renderer* renderer = nullptr;
    SDL_Texture* backgroundTexture = nullptr;
    TTF_Font* fonts[7]{};
    std::map<std::string, TextTexture> textCache;
    std::map<std::string, SDL_Texture*> iconCache;

    void fill(int x, int y, int width, int height, SDL_Color color);
    void gradientRect(int x, int y, int width, int height, SDL_Color top, SDL_Color bottom);
    void sceneBackground();
    void waves();
    void outline(int x, int y, int width, int height, SDL_Color color);
    void line(int x1, int y1, int x2, int y2, SDL_Color color);
    void circleMark(int centerX, int centerY, int radius, SDL_Color color);
    void triangleMark(int x, int y, int size, SDL_Color color);
    void glyph(Glyph kind, int x, int y);
    int textWidth(const std::string& value, FontSize size);
    void text(int x, int y, const std::string& value, FontSize size, SDL_Color color, int maxWidth = 0);
    void rightText(int right, int y, const std::string& value, FontSize size, SDL_Color color);
    void centeredText(int centerX, int y, const std::string& value, FontSize size, SDL_Color color);
    int paragraph(int x, int y, int width, const std::string& value, FontSize size, SDL_Color color, int lineHeight);
    void tag(int x, int y, int width, const std::string& label, SDL_Color foreground, SDL_Color background);
    void progressBar(int x, int y, int width, int height, int percent);
    void tileIcon(int index, int x, int y, SDL_Color color, int size = 48);
    bool icon(const std::string& path, int x, int y, int size);
    void coverPlaceholder(int index, int x, int y, int width, int height);
    void scrollIndicator(int x, int y, int height, int first, int visible, int total);

    void header(const AppState& state);
    void footer(const AppState& state);
    void footerHints(const AppState& state, const std::vector<Hint>& hints, const std::string& status);
    void pageHeading(const AppState& state, const char* label, const char* title);
    void home(const AppState& state);
    void backup(const AppState& state);
    void restore(const AppState& state);
    void installer(AppState& state);
    void settings(const AppState& state);
    void information(AppState& state);
    int paragraphHeight(int width, const std::string& value, FontSize size, int lineHeight);
    void menu(const AppState& state);
    void dialog(const AppState& state);
    void operation(const AppState& state);
    void helpOverlay(const AppState& state);
    void safeAreaOverlay();
    TextTexture* getText(const std::string& value, FontSize size, SDL_Color color);
};
