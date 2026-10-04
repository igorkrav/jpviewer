/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#include <iostream>
#include "ScreenView.h"
#include "jpegImage.h"
#include "shader.h"
#include "Texture.h"
#include "ScreenModel.h"
#include "ctools.h"

// Linked shaders for linux
#ifdef _MSC_VER
#include "resource.h"
#elif defined(__GNUC__)

extern const char _binary_render_fs_start[];
extern const char _binary_render_fs_end[];
extern const char _binary_render_vs_start[];
extern const char _binary_render_vs_end[];

#endif

ScreenView::ScreenView(int width, int height, int xpos, int ypos, const wchar_t* windowName)
    : width(width)
    , height(height)
    , xpos(xpos)
    , ypos(ypos)
    , is_init(false)
    , window(nullptr)
    , sh(nullptr)
    , VBO(static_cast<unsigned int>(-1))
    , VAO(static_cast<unsigned int>(-1))
{
    initOpenGL();
}

ScreenView::~ScreenView()
{
    cleanup();
}

bool ScreenView::isValid() const
{
    if (sh == nullptr || !sh->getShaderProgram()) return false;
    return is_init;
}

void ScreenView::initOpenGL()
{
    is_init = false;

    if (!glfwInit()) return;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(width, height, "JPEG OpenGL Renderer", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return;
    }

    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK) {
        return;
    }

    glfwSetWindowPos(window, xpos, ypos);
    setupShader();

    is_init = true;
}

std::string makestr(const char* s, const char* e) {
    if (!s) return std::string();
    if (!e) return std::string();
    if (s>=e) return std::string();
    int len = static_cast<int>( e - s) ;
    return std::string(s, len);
}
void ScreenView::setupShader()
{
#ifdef _MSC_VER
    sh = std::make_unique<shader>(IDR_SHADER_VS, IDR_SHADER_FS);
#elif defined(__GNUC__)
    if ( _binary_render_fs_start && _binary_render_fs_end) {
        std::string fs = makestr(_binary_render_fs_start, _binary_render_fs_end);
        std::string vs = makestr(_binary_render_vs_start, _binary_render_vs_end);
        sh = std::make_unique<shader>(vs.c_str(), fs.c_str());
    }
    else {
        sh = std::make_unique<shader>();
    }
#endif // _MSC_VER

    sh->compileShader();
}

void ScreenView::setupImage(ScreenModel& model)
{
    const Image* jpeg = model.getCurrentImage();
    if (!jpeg) return;

    if (jpeg->is_loaded() && !jpeg->is_texture()) {
        // Note: Casting away const for load_texture if needed
        const_cast<Image*>(jpeg)->load_texture();
    }

    if (!model.isImageReady())
    {
        auto name = jpeg->get_filename_only();
        wchar_t title_buffer[256];
        swprintf(title_buffer, 256, L"%d/%d %ls",
            model.getCurrentImageIndex() + 1, model.getImageCount(),
            name.c_str());

        setWindowTitle(title_buffer);
        model.setImageReady(true);
    }
}

void ScreenView::updateVertices(const ScreenModel& model)
{
    glViewport(0, 0, width, height);

    const Image* jpeg = model.getCurrentImage();
    if (!jpeg) return;

    float scalex = model.getScale();
    float scaley = model.getScale();

    auto windowAspect = model.getWindowAspectRatio();
    auto imageAspect = model.getAspectRatio();
    if (windowAspect > imageAspect) {
        // Window is wider than the image -> Pillarbox
        scalex = model.getScale() / windowAspect * imageAspect;
    }
    else {
        scaley = model.getScale() * windowAspect / imageAspect;
    }

    float vertices[] = {
        -scalex + model.getPositionX(),  scaley + model.getPositionY(),  0.0f, 1.0f,
        -scalex + model.getPositionX(), -scaley + model.getPositionY(),  0.0f, 0.0f,
         scalex + model.getPositionX(), -scaley + model.getPositionY(),  1.0f, 0.0f,

        -scalex + model.getPositionX(),  scaley + model.getPositionY(),  0.0f, 1.0f,
         scalex + model.getPositionX(), -scaley + model.getPositionY(),  1.0f, 0.0f,
         scalex + model.getPositionX(),  scaley + model.getPositionY(),  1.0f, 1.0f
    };

    if (VAO == static_cast<unsigned int>(-1)) {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
    }

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Texture coordinate attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

void ScreenView::render(ScreenModel& model)
{
    setupImage(model);

    const Image* jpeg = model.getCurrentImage();
    if (!jpeg) return;

    if (jpeg->is_texture()) {
        updateVertices(model);
    }
    if (!isValid()) return;

    renderFrame(model);
}

void ScreenView::renderFrame(const ScreenModel& model)
{
    const Image* jpeg = model.getCurrentImage();
    if (!jpeg) return;

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (jpeg->is_loaded() && !jpeg->is_texture()) {
        const_cast<Image*>(jpeg)->load_texture();
    }

    if (isValid() && jpeg->is_texture())
    {
        glUseProgram(sh->getShaderProgram());
        float ww, wc, mpix, inverted;
        sh->SetValuef("ww", ww = jpeg->GetWW());
        sh->SetValuef("wc", wc = jpeg->GetWC());
        //sh->SetValuef("inverted", 0); inverted = jpeg->isBWinverted());
        sh->SetValuef("inverted", inverted = jpeg->isBWinverted());

        if (jpeg->get_precision() == 12) {
            sh->SetValuef("max_pixel", 0.0625); // 1/16 for 12-bit images
        }
        else
            sh->SetValuef("max_pixel", 1.0f);

        glBindTexture(GL_TEXTURE_2D, jpeg->get_texture()->get_texture());

        GLint* swmask = NULL;
        if (jpeg->get_texture()->is_grayscale()) {
            // convert red channel to all-the-same(gray) for the shader
            GLint swizzleMask[] = { GL_RED, GL_RED, GL_RED, GL_ONE };
            swmask = swizzleMask;
        }
        else {
            GLint swizzleMask[] = { GL_RED, GL_GREEN, GL_BLUE, GL_ALPHA };
            swmask = swizzleMask;
        }
        glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swmask);

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glUseProgram(0);
    }
    else {
        no_image();
    }

    glfwSwapBuffers(window);
    glfwPollEvents();
}

void ScreenView::no_image()
{
    // add a simple placeholder rendering when no image is available
}

void ScreenView::setWindowTitle(const std::wstring& title)
{
    if (window) {
        glfwSetWindowTitle(window, wstring_to_string(title).c_str());
    }
}

void ScreenView::cleanup()
{
    if (VAO != static_cast<unsigned int>(-1)) {
        glDeleteVertexArrays(1, &VAO);
    }
    if (VBO != static_cast<unsigned int>(-1)) {
        glDeleteBuffers(1, &VBO);
    }

    if (sh) sh.reset();

    if (window) {
        glfwDestroyWindow(window);
        window = nullptr;
    }
    glfwTerminate();
}

void ScreenView::moveWindow(int dx, int dy)
{
    int xpos, ypos;
    glfwGetWindowPos(window, &xpos, &ypos);
    glfwSetWindowPos(window, xpos + dx, ypos + dy);
}
