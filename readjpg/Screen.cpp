/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#ifdef _MSC_VER
#include <windows.h>
#endif

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "Screen.h"
#include "ScreenModel.h"
#include "ScreenView.h"
#include "ScreenController.h"
#include "jpegImage.h"
#include <iostream>
#include <ctools.h>
#include "RjConfig.h"

Screen::Screen(const wchar_t* name)
    : fname(name)
{
}

Screen::~Screen()
{
    if (view)
        view->HideWindow();
    // Cleanup in reverse order of initialization
    controller.reset();
    model->shutdown();
    model.reset();
    view.reset();
}

bool Screen::isInitialized() const
{
    if (!view || !view->isInitialized()) return false;
    if (!model
        // lets comment it for the moment
        // || !model->getCurrentImage()
        ) return false;
    return true;
}

bool Screen::isOk() const
{
    if (!view || !view->isValid()) return false;
    if (!model) return false;
    
    const auto* jpeg = model->getCurrentImage();
    return jpeg;//&& jpeg->is_texture();
}

void Screen::run()
{
    // read config
    int width(WWIDTH);
    int height(WHEIGHT);

    int xpos(XPOS);
    int ypos(YPOS);
    int cache_count(CACHE_COUNT);

    int fullscreen = 0;
    std::string font(FONT_PATH);

    std::unique_ptr<RjConfig> config = std::make_unique<RjConfig>();
    if (config) {
        if (config->read_config()) {
            config->fill(width, height,
                xpos, ypos, fullscreen, font);
        }
    }

    checkFontFile(font, config->getFontConfig());

    // Initialize MVC components in order
    model = std::make_unique<ScreenModel>(
        width,
        height,
        fname.c_str(),
        cache_count,
        config->getExtFilter());
    model->setConfigPath(config->getPath());

    view = std::make_unique<ScreenView>(
        width,
        height,
        xpos,
        ypos,
        L"JPEG OpenGL Renderer",
        fullscreen,
        font.c_str(),
        config->getFontSize());

    controller = std::make_unique<ScreenController>(*model, *view);

    // Setup input callbacks
    controller->setupCallbacks();

    if (!isInitialized()) return;

        // switch to fullscreen mode if configured
    if (view->getFullscreen()) {
        view->setFullscreen();
    }

    const auto* jpeg = model->getCurrentImage();
    if (!jpeg || !jpeg->is_loaded())// return;
    { }
    else {
        // Setup initial viewport
        model->updateViewport(view->getWidth(), view->getHeight(),
            jpeg->get_width(), jpeg->get_height());
    }

    // Run main application loop
    mainLoop();

    RjConfig cfg(
        "rjp",
        view->getWndWidth(),
        view->getWndHeight(),
        view->getXpos(),
        view->getYpos(),
        view->getFullscreen(),
        view->getFont(),
        model->getCacheCount(),
        model->getExtFilter(),
        view->getFontSize() > 0 ? view->getFontSize() : 24);
    cfg.saveConfig();
}

void Screen::mainLoop()
{
    while (!shouldClose()) {
        onFrame();
    }
}

void Screen::onFrame()
{
// DEBUG
//std::cout << "1: start frame\n";

    // Render current frame
    if (!model->isNoImage()) {
        view->CheckWndTitle(*model);

    }
    if (model->isLoaded()) {
        if (isOk()) {
            model->checkImage();
            view->render(*model);
        }
        else {
            // Fallback if not ready
            //glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
            //glClear(GL_COLOR_BUFFER_BIT);
            view->no_image(*model);
        }
    }
    else {
            view->no_image(*model);
        
    }
    glfwSwapBuffers(view->getWindow());
    // Poll input events (Controller will handle them)
    glfwPollEvents();
// DEBUG
//std::cout << "1: end frame\n";
}

bool Screen::shouldClose() const
{
    return glfwWindowShouldClose(view->getWindow());
}

void Screen::checkFontFile(std::string& font, const char* fontConfig)
{
    if (font.empty()) {
#ifdef _MSC_VER
        std::string msg("Can't find font ");
        msg += fontConfig;
        MessageBoxA(NULL, msg.c_str(), "rjp", MB_OK);
#else
        std::cout << "Can't find font " << font.c_str() << "\n";
#endif
    }
}
