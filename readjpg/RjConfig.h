/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#pragma once
#include <iostream>
#include <string>
#include <filesystem>

#define APPNAME "rjp"
// default window size
constexpr int WWIDTH = 1100;
constexpr int WHEIGHT = 650;
constexpr int CACHE_COUNT = 10;

constexpr int XPOS = 100;
constexpr int YPOS = 100;
constexpr int DEF_FONT_SIZE = 24;

#ifdef _MSC_VER
// font defs
#define FONT_PATH_ARIAL "C:\\Windows\\Fonts\\arial.ttf"
#define FONT_PATH "C:\\Windows\\Fonts\\consola.ttf"

#elif defined(__GNUC__)
#define FONT_PATH "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
#endif

class RjConfig
{
public:
    RjConfig() = default;
    RjConfig(const char* appName, int width, int height, int x, int y,
        int fullscreen, const char* font, int cache_count, int ext_filter,
        int font_size);

    int read_config();
    void fill(int& w, int& h, int& xpos, int& ypos, int& fscreen, std::string& fnt) {
        w = width;
        h = height;
        x = xpos;
        y = ypos;
        fscreen = fullscreen;
        fnt = font;
    }


    bool saveConfig() {
        return saveConfig(
            appName,
            width,
            height,
            x,
            y,
            fullscreen,
            cache_count,
            font.c_str(),
            font_size);
    }
    bool saveConfig(
        const char* appName,
        int width,
        int height,
        int x,
        int y,
        int fullscreen,
        int cache_count,
        const char* font,
        int font_size);

    // Config file path
    const char* getPath() const { return cfg_path.c_str(); }
    // Getter methods
    const char* getAppName() const { return appName; }
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    int getX() const { return x; }
    int getY() const { return y; }
    int getFullscreen() const { return fullscreen; }
    int getExtFilter() const { return ext_filter; }
    const char* getFont() const { return font.c_str(); }
    const char* getFontConfig() const { return font_config.c_str(); }
    int getFontSize() const { return font_size; }

private:
    std::filesystem::path findConfigFilePath(const char* appName);
    bool check_config(const char* path);

    bool writeConfig(const char* appName, const char* path,
        int width,
        int height,
        int x,
        int y,
        int fullscreen,
        int cache_count,
        const char* font,
        int font_size);

    bool printConfig(const char* appName, const char* path,
        int width,
        int height,
        int x,
        int y,
        int fullscreen,
        const char* font);

    std::string cfg_path;
    const char* appName = APPNAME;
    int width = WWIDTH;
    int height = WHEIGHT;
    int x = XPOS;
    int y = YPOS;
    int fullscreen = 0;
    int cache_count = CACHE_COUNT;
    int ext_filter = 0;
    std::string font = FONT_PATH;
    std::string font_config = "";
    int font_size = 24;
};
