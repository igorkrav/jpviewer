/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#include "toml.hpp"

#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstdlib>
//#include <regex>

#include "RjConfig.h"
#include <ctools.h>

namespace fs = std::filesystem;

RjConfig::RjConfig(const char* appName, int width, int height, int x, int y,
                   int fullscreen, const char* font, int cache_count, int ext_filter, int font_size)
    : appName(appName)
    , width(width), height(height), x(x), y(y)
    , fullscreen(fullscreen)
    , font(font)
    , cache_count(cache_count)
    , font_config("")
    , ext_filter(ext_filter)
    , font_size(font_size)
{
}

int RjConfig::read_config()
{
    try {
        std::filesystem::path path = RjConfig::findConfigFilePath("rjp");
        // check if exists
        check_config(path.string().c_str());
        cfg_path = path.string().c_str();

        // Load and parse the configuration file
        auto config = toml::parse_file(path.c_str());

        // Read specific values (with fallbacks if they don't exist)
        width = config["window"]["width"].value_or(width);
        height = config["window"]["height"].value_or(height);
        x = config["window"]["xpos"].value_or(x);
        y = config["window"]["ypos"].value_or(y);
        fullscreen = config["window"]["fullscreen"].value_or(fullscreen);
        font = config["window"]["font"].value_or(font);
        cache_count = config["window"]["cache_count"].value_or(cache_count);
        ext_filter = config["window"]["ext_filter"].value_or(ext_filter);
        font_size = config["window"]["font_size"].value_or(font_size);
        if (font_size < 8) font_size = DEF_FONT_SIZE;

        // check does file exists
        fs::path fontPath (font);
        if (!fs::exists(fontPath)) {
            if (!fs::exists(fs::path(FONT_PATH))) {
                font_config = font;
                font = "";
            }
            else {
                font_config = font;
                font = FONT_PATH;
            }
        }
    }
    catch (const toml::parse_error& err) {
        std::cerr << "Error reading config file: " << std::endl;
        std::cerr << err.what() << std::endl;
        return false;
    }

    // check config
    if (width < 10) width = WWIDTH;
    if (height < 10) height = WHEIGHT;
    if (fullscreen < 0 || fullscreen > 1)
        fullscreen = 0;

    return true;
}

std::filesystem::path RjConfig::findConfigFilePath(const char* appName)
{
    // check if local config file exists in current directory
    fs::path localConfig = fs::current_path() / "config.toml";
    if (fs::exists(localConfig)) {
        std::cout << "Using local config file: " << localConfig << std::endl;
        return localConfig;
    }
    fs::path configDir;

#if defined(_WIN32)
    // --- WINDOWS PATHING ---
    // Look for C:\Users\Username\AppData\Roaming
    const char* appData = std::getenv("APPDATA");
    if (appData) {
        configDir = fs::path(appData) / appName;
    }
    else {
        configDir = fs::path("."); // Fallback to current directory
    }
#else
    // --- LINUX PATHING ---
    const char* xdgConfig = std::getenv("XDG_CONFIG_HOME");
    if (xdgConfig) {
        configDir = fs::path(xdgConfig) / appName;
    }
    else {
        const char* homeDir = std::getenv("HOME");
        if (homeDir) {
            configDir = fs::path(homeDir) / ".config" / appName;
        }
        else {
            configDir = fs::path(".");
        }
    }
#endif

    // Ensure the folder structure exists
    try {
        if (configDir != ".") {
            fs::create_directories(configDir);
        }
    }
    catch (...) {
        configDir = fs::path(".");
    }
    localConfig = configDir / "config.toml";

    if (fs::exists(localConfig)) {
        std::cout << "Using local config file: " << localConfig << std::endl;
        return localConfig;
    }

    return configDir / "config.toml";
}

bool RjConfig::saveConfig(const char* appName,
    int width,
    int height,
    int x,
    int y,
    int fullscreen,
    int cache_count,
    const char* font,
    int font_size)
{
    std::filesystem::path fpath = RjConfig::findConfigFilePath("rjp");

    // check if local config file exists in current directory
    fs::path localConfig = fs::current_path() / "config.toml";

    // saving config file
    std::cout << "saving config file: " << fpath.string().c_str() << std::endl;

// DEBUG
    //printConfig(appName, fpath.string().c_str(),
    //    width,
    //    height,
    //    x,
    //    y,
    //    fullscreen,
    //    font);
// DEBUG

    if (!writeConfig(appName, fpath.string().c_str(),
        width,
        height,
        x,
        y,
        fullscreen,
        cache_count,
        font,
        font_size))
    {
        std::cout << "Failed to save config file" << std::endl;
    }

    return true;
}

bool RjConfig::writeConfig(const char* appName, const char* fpath,
    int width,
    int height,
    int x,
    int y,
    int fullscreen,
    int cache_count,
    const char* font,
    int font_size)
{
    std::ofstream configFile;
    configFile.exceptions(std::ofstream::failbit | std::ofstream::badbit);

    try {
        configFile.open(fpath);

        std::string fontpath(font);
        replaceAll(fontpath, "\\", "\\\\");

        if (configFile.is_open()) {
            configFile << "# Default configuration for " << appName << "\n";
            configFile << "[window]\n";
            configFile << "width  = " << width << "\n";
            configFile << "height = " << height << "\n";
            configFile << "xpos = "   << x << "\n";
            configFile << "ypos = "   << y << "\n";
            configFile << "fullscreen = " << fullscreen << "\n";
            configFile << "cache_count = " << cache_count << "\n";
            configFile << "ext_filter = " << ext_filter << "\n";
            configFile << "font = \"" << fontpath << "\"\n";
            configFile << "font_size = " << font_size << "\n";
            configFile.close();
        }
    }
    catch (const std::ios_base::failure& e) {
        std::cerr << "File I/O Error saving config: " << e.what() << "\n";
        std::cerr << "Error Code: " << e.code() << "\n";
        return false;
    }
    return true;
}

bool RjConfig::printConfig(const char* appName, const char* path, int width, int height, int x, int y, int fullscreen, const char* font)
{
    std::string fontpath(font);
    replaceAll(fontpath, "\\", "\\\\");

    std::cout << "# Default configuration for " << appName << "\n";
    std::cout << "[window]\n";
    std::cout << "width  = " << width << "\n";
    std::cout << "height = " << height << "\n";
    std::cout << "xpos = " << x << "\n";
    std::cout << "ypos = " << y << "\n";
    std::cout << "fullscreen = " << fullscreen << "\n";
    std::cout << "font = \"" << fontpath << "\"\n";

    return true;
}


bool RjConfig::check_config(const char* path)
{
    try {

        std::filesystem::path fpath = path;
        if (!fs::exists(fpath)) {
            std::cout << "Config file not found, creating default config at: " <<
                fpath << std::endl;

            saveConfig();
        }

        return true;
    }
    catch (const std::exception& err) {
        std::cerr << "Error creating config file: " << path << std::endl;
        std::cerr << err.what() << path << std::endl;
       return false;
    }
}
