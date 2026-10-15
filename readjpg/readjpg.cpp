/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */
#ifdef _MSC_VER
#include <windows.h>
//#include <tchar.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <memory>

#include "Screen.h"

#include "toml.hpp"
#include "tomlx.h"
#include "ctools.h"
#include "LibraryInit.h"

int read_config();
void help(const char *name);

// default window size
constexpr int WWIDTH = 1100;
constexpr int WHEIGHT = 650;

int winWidth (WWIDTH);
int winHeight (WHEIGHT);

int xpos = 100;
int ypos = 100;
int fullscreen = 0;

void start(const wchar_t* name)
{
    InitializeImageLib();

    read_config();

    //std::cout << "Opening image: " << name << std::endl;
    std::unique_ptr<Screen> screen =
        std::make_unique<Screen>(winWidth, winHeight,
            xpos, ypos, name, fullscreen);

    if (screen) {
        screen->run();
    }
}


// run no-console on Windows when subsystem is Windows 
#ifdef _MSC_VER
int APIENTRY wWinMain(HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    wchar_t*  lpCmdLine,
    int       nCmdShow)
{
    int NumArgs = 0;
    LPWSTR* params = CommandLineToArgvW(lpCmdLine, &NumArgs);

    if (NumArgs < 1) {
        printf("Usage: rjp <image.jpg>\n");
    }
    else
    {
        start(params[0]);
    }

    return 0;
}
#endif

int main(int argc, char* argv[])
{
    if (argc < 2) {
        help(argv[0]);
        return -1;
    }
    std::string name(argv[1]);
    start(string_to_wstring(name).c_str());
}


int read_config()
{
    try {
        std::filesystem::path path = tomlx::getConfigFilePath("rjp");
        // Load and parse the configuration file
        auto config = toml::parse_file(path.c_str());

        // Read specific values (with fallbacks if they don't exist)
        winWidth = config["window"]["width"].value_or(winWidth);
        winHeight = config["window"]["height"].value_or(winHeight);
        xpos = config["window"]["xpos"].value_or(xpos);
        ypos = config["window"]["ypos"].value_or(ypos);
        fullscreen = config["window"]["fullscreen"].value_or(fullscreen);
    }
    catch (const toml::parse_error& err) {
        (void)err; // Suppress unused variable warning
        //return 1;
    }

    // check config
    if (winWidth < 10) winWidth = WWIDTH;
    if (winHeight < 10) winHeight = WHEIGHT;
    if (fullscreen < 0 || fullscreen > 1)
        fullscreen = 0;


    return 0;
}

void help(const char *name)
{
    std::cout << "OGL viewer v0.55\n"
        << std::endl;
    std::cout << "Usage:\n"
        << name
        << " <[image.jpg|image.jxl]>\n"
        << std::endl;
}
