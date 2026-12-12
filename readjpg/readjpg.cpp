/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */
#ifdef _MSC_VER
#include <windows.h>
#else
#include <clocale>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <memory>

#include "Screen.h"

#include "RjConfig.h"
#include "ctools.h"
#include "LibraryInit.h"

void help(const char *name);
void help(const wchar_t* name);


void start(const wchar_t* name)
{
    InitializeImageLib();

    //std::cout << "Opening image: " << name << std::endl;
    std::unique_ptr<Screen> screen =
        std::make_unique<Screen>(name);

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

int wmain(int argc, wchar_t* argv[])
{
    if (argc < 2) {
        help(argv[0]);
        return -1;
    }
    std::wstring name(argv[1]);
    start(name.c_str());

    return 0;
}
#else

std::wstring utf8ToWstring(const char* str) {
    if (!str) return L"";

    // 1. Get the required number of wide characters (excluding null terminator)
    std::size_t len = std::mbstowcs(nullptr, str, 0);
    if (len == static_cast<std::size_t>(-1)) {
        // Invalid UTF-8 sequence encountered
        return L"";
    }

    // 2. Allocate buffer and perform the conversion
    std::wstring wstr(len, L'\0');
    std::mbstowcs(wstr.data(), str, len + 1);
    return wstr;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        help("jpdcm");
        return -1;
    }
    // Crucial: Without this, C++ starts in the "C" (ASCII-only) locale
    // and mbstowcs will fail on any non-ASCII character!
    std::setlocale(LC_ALL, "");

    std::vector<std::wstring> wargs;
    wargs.reserve(argc);

    for (int i = 0; i < argc; ++i) {
        wargs.push_back(utf8ToWstring(argv[i]));
    }

    // If you specifically need a C-style wchar_t* array (e.g., to pass to a C API):
    std::vector<wchar_t*> wargv;
    wargv.reserve(wargs.size() + 1);
    for (auto& w : wargs) {
        wargv.push_back(w.data());
    }
    wargv.push_back(nullptr); // Standard null-terminated argv convention

    std::wstring name(wargs[1]);
    start(name.c_str());

    return 0;
}
#endif




void help(const char* name)
{
    std::cout << "OGL viewer v0.55\n"
        << std::endl;
    std::cout << "Usage:\n"
        << name
        << " <[image.jpg|image.jxl]>\n"
        << std::endl;
}
void help(const wchar_t* name)
{
    std::cout << "OGL viewer v0.55\n"
        << std::endl;
    std::wcout << "Usage:\n"
        << name
        << " <[image.jpg|image.jxl]>\n"
        << std::endl;
}
