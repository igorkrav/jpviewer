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

#include "RjConfig.h"
#include "ctools.h"
#include "LibraryInit.h"

void help(const char *name);


void start(const wchar_t* name)
{
    int winWidth(WWIDTH);
    int winHeight(WHEIGHT);

    int xpos(XPOS);
    int ypos(YPOS);

    int fullscreen = 0;
    std::string font(FONT_PATH);

    InitializeImageLib();

    std::unique_ptr<RjConfig> config = std::make_unique<RjConfig>();
    if (config) {
        if (config->read_config()) {
            config->fill(winWidth, winHeight,
                xpos, ypos, fullscreen, font);
        }
    }

    if (font.empty()) {
#ifdef _MSC_VER
        std::string msg("Can't find font ");
        msg += config->getFontConfig();
        MessageBoxA(NULL, msg.c_str(), "rjp", MB_OK);
#else
        std::cout << "Can't find font " << font.c_str() << "\n";
#endif
    }

    //std::cout << "Opening image: " << name << std::endl;
    std::unique_ptr<Screen> screen =
        std::make_unique<Screen>(winWidth, winHeight,
            xpos, ypos, name, fullscreen, font.c_str());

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
    if (wcslen(lpCmdLine) < 1) {
        ::MessageBoxA(NULL, "Usage: rjp <image.jpg>\n", "OGL viewer v0.55", MB_OK);
        return 0;
    }

    int NumArgs = 0;
    LPWSTR* params = CommandLineToArgvW(lpCmdLine, &NumArgs);

    if (NumArgs < 1) {
        ::MessageBoxA(NULL, "Usage: rjp <image.jpg>\n", "OGL viewer v0.55", MB_OK);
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



void help(const char *name)
{
    std::cout << "OGL viewer v0.55\n"
        << std::endl;
    std::cout << "Usage:\n"
        << name
        << " <[image.jpg|image.jxl]>\n"
        << std::endl;
}
