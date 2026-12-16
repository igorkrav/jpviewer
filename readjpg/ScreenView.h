/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <memory>
#include <string>

class jpegImage;
class shader;
class ScreenModel;
class FontRenderer;

class ScreenView
{
public:
    ScreenView(int width, int height, int xpos, int ypos, const wchar_t* windowName, int fullscreen,
        const char* font, int font_size);
    ~ScreenView();

    GLFWwindow* getWindow() const { return window; }
    bool isInitialized() const { return is_init; }
    bool isValid() const;

    void CheckWndTitle(ScreenModel& model);
    void HideWindow() {
        if (window) {
            glfwHideWindow(window);
        }
    }

    // Settings
    int  getFontSize() const { return font_size; }
    void setFontSize(int size); // { font_size = size; }
    void incFontSize() {
        if (font_size < 100)
            setFontSize(font_size + 1);
    }
    void decFontSize() {
        if (font_size > 6)
            setFontSize(font_size - 1);
    }

    // Rendering
    void render(ScreenModel& model);

    // Window queries
    int getWidth() const noexcept { return width; }
    int getHeight() const noexcept { return height; }
    int getWndWidth() const noexcept
    {
        if (windowedWidth > 0)
            return windowedWidth;
        return width;
    }
    int getWndHeight() const noexcept
    {
        if (windowedHeight > 0)
            return windowedHeight;
        return height;
    }
    int getXpos() const noexcept { return xpos; }
    int getYpos() const noexcept { return ypos; }
    int getFullscreen() const noexcept { return isFullscreen ? 1 : 0; }
    const char* getFont() const noexcept { return font.c_str(); }

    void refreshWindowPos();
    void setWpos(int x, int y)
    {
        if (x > 0 && y > 0 && !isFullscreen) {
            xpos = x;
            ypos = y;
        }
    }

    void setWSize(int w, int h)
    {
        if (w <= 0 || h <= 0)
            return;
        width = w; height = h;
    }
    void setWidth(int v) {
        width = v;
    }
    void setHeight(int v) {
        height = v;
    }

    void moveWindow(int dx, int dy);

    void no_image(ScreenModel& model); // handle no image state

    void showMessage(const char* txt, const char* txt2 = nullptr);

    // Title management
    void setWindowTitle(const std::wstring& title);
    void switchFullscreen();
    void setFullscreen();

private:
    // Window state
    bool isFullscreen = false;          // Track fullscreen state
    int width = 0;
    int height = 0;
    int windowedWidth = 0;              // Store windowed mode dimensions
    int windowedHeight = 0;
    int xpos = 0;
    int ypos = 0;
    bool is_init = false;
    GLFWwindow* window = nullptr;
    std::unique_ptr<FontRenderer> fontRenderer;// = nullptr;
    std::string font;
    int         font_size;

    // Graphics resources
    std::unique_ptr<shader> sh;// = nullptr;
    unsigned int VBO = static_cast<unsigned int>(-1);
    unsigned int VAO = static_cast<unsigned int>(-1);

    // Initialization
    void initOpenGL();
    void setupShader();
    void setupFont();
    void setFontProjection();
    void setupImage(ScreenModel& model);
    void updateVertices(const ScreenModel& model);
    void cleanup();
    void renderFrame(ScreenModel& model);
    void drawHelp(ScreenModel& model);
    void drawNames(ScreenModel& model);
};
