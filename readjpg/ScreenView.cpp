/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#include <iostream>
#include "ScreenView.h"
#include "DicomImage.h"
#include "ImageData.h"
#include "shader.h"
#include "Texture.h"
#include "ScreenModel.h"
#include "ctools.h"
//#include "strconv.h"
#include "FontRenderer.h"

// Linked shaders for linux
#ifdef _MSC_VER
#include "resource.h"

// font defs
//#define FONT_PATH_ARIAL "C:\\Windows\\Fonts\\arial.ttf"
//#define FONT_PATH "C:\\Windows\\Fonts\\consola.ttf"

#elif defined(__GNUC__)

extern const char _binary_render_fs_start[];
extern const char _binary_render_fs_end[];
extern const char _binary_render_vs_start[];
extern const char _binary_render_vs_end[];

//#define FONT_PATH "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
#endif

#define HELP_COLOR (glm::vec3(1.0f, 1.0f, 0.0f))
#define HELP_COLOR2 (glm::vec3(1.0f, 1.0f, 1.0f))
GLfloat HELP_BKCOLOR[4] = { 0.18f, 0.07f, 0.0f, 0.5f };
GLfloat FILES_BKCOLOR[4] = { 0.08f, 0.08f, 0.17f, 0.5f };

ScreenView::ScreenView(int width, int height, int xpos, int ypos, const wchar_t* windowName, int fullscreen,
    const char* font, int font_size)
    : width(width)
    , height(height)
    , xpos(xpos)
    , ypos(ypos)
    , is_init(false)
    , window(nullptr)
    , sh(nullptr)
    , VBO(static_cast<unsigned int>(-1))
    , VAO(static_cast<unsigned int>(-1))
    , isFullscreen(fullscreen == 1)
    , font(font)
    , font_size(font_size)
    , windowedWidth(0)
    , windowedHeight(0)
    , fontRenderer(nullptr)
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

    // check window is on monitor monitor
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    int _xpos=0, _ypos=0;
    glfwGetMonitorPos(monitor, &_xpos, &_ypos);

    if (xpos < _xpos || xpos >= _xpos + mode->width)
        xpos = _xpos + 10;
    if (ypos < _ypos || ypos >= _ypos + mode->height)
        ypos = _ypos + 10;

    glfwSetWindowPos(window, xpos, ypos);

    setupShader();
    setupFont();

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

void ScreenView::setupFont()
{
    //if ()
    fontRenderer = std::make_unique<FontRenderer>(font, font_size);
    if (!fontRenderer) {
        std::cerr << "Failed to initialize FontRenderer." << std::endl;
        return;
    }
    setFontProjection();
}

void ScreenView::setFontProjection()
{
    if (fontRenderer)
        fontRenderer->SetProjection(width, height);
}

void ScreenView::setupImage(ScreenModel& model)
{
    const Image* jpeg = model.getCurrentImage();
    if (!jpeg) return;

    if (jpeg->is_loaded() && !jpeg->is_texture()) {
        // Note: Casting away const for load_texture if needed
        const_cast<Image*>(jpeg)->load_texture();
    }

    CheckWndTitle(model);
}

void ScreenView::updateVertices(const ScreenModel& model)
{
    glViewport(0, 0, width, height);
    setFontProjection();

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

    float vertices2[] = {
        -scalex + model.getPositionX(),  scaley + model.getPositionY(),  0.0f, 1.0f,
        -scalex + model.getPositionX(), -scaley + model.getPositionY(),  0.0f, 0.0f,
         scalex + model.getPositionX(), -scaley + model.getPositionY(),  1.0f, 0.0f,

        -scalex + model.getPositionX(),  scaley + model.getPositionY(),  0.0f, 1.0f,
         scalex + model.getPositionX(), -scaley + model.getPositionY(),  1.0f, 0.0f,
         scalex + model.getPositionX(),  scaley + model.getPositionY(),  1.0f, 1.0f
    };

    float vertices[] = {
        -scalex + model.getPositionX(), -scaley + model.getPositionY(),  0.0f, 1.0f,  // top-left
        -scalex + model.getPositionX(),  scaley + model.getPositionY(),  0.0f, 0.0f,  // bottom-left
         scalex + model.getPositionX(),  scaley + model.getPositionY(),  1.0f, 0.0f,  // bottom-right
        -scalex + model.getPositionX(), -scaley + model.getPositionY(),  0.0f, 1.0f,  // top-left
         scalex + model.getPositionX(),  scaley + model.getPositionY(),  1.0f, 0.0f,  // bottom-right
         scalex + model.getPositionX(), -scaley + model.getPositionY(),  1.0f, 1.0f   // top-right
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

void ScreenView::CheckWndTitle(ScreenModel& model)
{
    if (!model.isImageReady())
    {
        auto name = model.getCurrentImage()->get_filename_only();
        wchar_t title_buffer[256];
        swprintf(title_buffer, 256, L"%d/%d %ls",
            model.getCurrentImageIndex() + 1, model.getImageCount(),
            name.c_str());

        setWindowTitle(title_buffer);
        model.setImageReady(true);
    }
}

void ScreenView::setFontSize(int size)
{
    font_size = size;
    if (fontRenderer) {
        fontRenderer->setFontSize(static_cast<float>(size));
        setFontProjection();
    }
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

void ScreenView::refreshWindowPos()
{
    glfwGetWindowPos(window, &xpos, &ypos);
    //glfwGetWindowSize(window, &windowedWidth, &windowedHeight);
}

void ScreenView::renderFrame(ScreenModel& model)
{
    Image* jpeg = model.getCurrentImage();
    if (!jpeg) return;

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (jpeg->is_loaded() && !jpeg->is_texture()) {
        const_cast<Image*>(jpeg)->load_texture();
    }

    if (isValid() && jpeg->is_texture())
    {
        bool issigned = false;
        int ppv = 0;
        glUseProgram(sh->getShaderProgram());
        float ww, wc, inverted;
        sh->SetValuef("ww", ww = jpeg->GetWW());
        sh->SetValuef("wc", wc = jpeg->GetWC());
        //sh->SetValuef("inverted", 0); inverted = jpeg->isBWinverted());
        sh->SetValuef("inverted", inverted = jpeg->isBWinverted());

        DicomImage* dcm = dynamic_cast<DicomImage*>(jpeg);

        if (dcm && nullptr != dcm->getImageData()) {
            auto& data = dcm->getImageData();
            sh->SetValuef("isSigned", issigned = data->getIsSigned());
            sh->SetValuei("ppv", ppv = data->GetPaddingValue());
        }
        else {
            sh->SetValuef("isSigned", false);
            sh->SetValuei("ppv", 0);
        }

        switch (jpeg->get_precision()) {
        case 8:
            sh->SetValuef("max_pixeli", 255);
            sh->SetValuef("max_pixel", 1.0f);
            break;
        case 12:
            //sh->SetValuef("max_pixeli", 4095);
            sh->SetValuef("max_pixeli", 65535);
            sh->SetValuef("max_pixel", 0.0625f); // 1/16 for 12-bit images
            break;
        case 16:
            sh->SetValuef("max_pixeli", 65535);
            sh->SetValuef("max_pixel", 1.0f);
            break;
        default:
            sh->SetValuef("max_pixeli", 65535);
            sh->SetValuef("max_pixel", 1.0f);
            break;
        }
        sh->SetMatrix2fv("uTransform", model.getStateMatrix().Data());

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
        no_image(model);
    }

    if (model.isModeShowNames()) {
        drawNames(model);
    }
    if (model.isModeHelp()) {
        drawHelp(model);
    }
}

void ScreenView::drawHelp(ScreenModel& model)
{
    float lineHeight = 1.8f * fontRenderer->GetTextHeight();

    glClearBufferfv(GL_COLOR, 0, HELP_BKCOLOR);
    int er = glGetError();

    int i = 0;
    for (const auto& str : ScreenModel::getHelpText()) {
        fontRenderer->DrawText(
            str.data(),
            10.f,
            15.f + (i++) * lineHeight,
            HELP_COLOR);
    }

    // config file path
    auto sz = fontRenderer->GetTextSize(model.getConfigPath());
    float left = width - sz.x - 20.f;

    fontRenderer->DrawText(
        model.getConfigPath(),
        left,
        10.f,
        HELP_COLOR2);

    //const auto& str = ScreenModel::getHelpText()[0];
    sz = fontRenderer->GetTextSize("Config:");
    left -= sz.x + 10.f;

    fontRenderer->DrawText("Config:",
        left,
        10.f,
        HELP_COLOR2);

    Image* jpeg = model.getCurrentImage();
    if (!jpeg) return;

    auto name = wstring_to_string(jpeg->get_filename_only());

    sz = fontRenderer->GetTextSize(name);
    auto left1 = width - sz.x - 20.f;
    if (left < left1)
        left1 = left;

    // filename
    fontRenderer->DrawText(
        name,
        left1,
        10.f + lineHeight*3.f,
        HELP_COLOR2);

    // dimensions
    fontRenderer->DrawText(
        left1,
        10.f + lineHeight*4.f,
        HELP_COLOR2,
        (char*) "%dx%d (%ld)",
        jpeg->get_width(),
        jpeg->get_height(),
        jpeg->get_width() * jpeg->get_height() * jpeg->get_depth()
    );
    // color depth
    fontRenderer->DrawText(
        left1,
        10.f + lineHeight * 5.f,
        HELP_COLOR2,
        (char*)"%dx%dbit",
        jpeg->get_depth(),
        jpeg->get_precision()
    );
    // orientation settings
    const char* fmt =
        (char*)(model.isIgnoreOrientation() ?
            "Orientation %-d (Ignored image metadata)" :
            "Orientation %-d (Using image metadata)");

    int orient = model.getStateMatrix().getTransform();
    std::string s = stdprintf(fmt, orient);

    fontRenderer->DrawText(
        left1,
        10.f + lineHeight * 6.f,
        HELP_COLOR2,
        s.c_str()); //         model.getStateMatrix().getTransform());
}

void ScreenView::drawNames(ScreenModel& model)
{
    float lineHeight = 1.8f * fontRenderer->GetTextHeight();

    glClearBufferfv(GL_COLOR, 0, FILES_BKCOLOR);
    int er = glGetError();

    float line = 0.f;
    
    for (int i = 0; i < model.getImageCount() && height > (int) line; ++i) {
        line = 15.f + i * lineHeight;
        fontRenderer->DrawText(
            wstring_to_string(model.getFileName(i)),
            10.f,
            line,
            HELP_COLOR2);
    }
}

void ScreenView::no_image(ScreenModel& model)
{
    if (!is_init) return;

    glViewport(0, 0, width, height);
    setFontProjection();

    if (model.isError()) {
        auto img = model.getCurrentImage();

        std::wstring name(L"");
        if (img)
            name = img->get_filename();

        showMessage(
            "Unable to load image",
            wstring_to_string(name).c_str()
        );
    }
    else if (!model.isDirRead()) {
        showMessage("Loading image...");
    }
    else if (model.getImageCount() < 1) {
        showMessage(
            "Image not found",
            wstring_to_string(model.getStartPath()).c_str()
        );
    }
    else {
        auto img = model.getCurrentImage();// getFileName();
        std::wstring name(L"");
        if (img)
            name = img->get_filename();
        showMessage("Loading image...", wstring_to_string(name).c_str());
    }

}

void ScreenView::showMessage(const char* txt, const char* txt2)
{
    // add a simple placeholder rendering when no image is available
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (txt) {
        glm::vec2 sz = fontRenderer->GetTextSize(txt);

        float tw = sz.x;
        float left = (width - tw) / 2.f;
        fontRenderer->DrawText(txt, //"Unable to load image",
            left,
            height / 2.f, glm::vec3(1.0f, 0.0f, 0.0f));
    }
    if (!txt2) return;

    glm::vec2 sz = fontRenderer->GetTextSize(txt2);
    float lineHeight = 1.8f * sz.y;
    float tw = sz.x;
    float left = (width - tw) / 2.f;
    fontRenderer->DrawText(txt2, //"Unable to load image",
        left,
        height / 2.f + lineHeight, glm::vec3(1.0f, 0.0f, 0.0f));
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
    glfwGetWindowPos(window, &xpos, &ypos);
    glfwSetWindowPos(window, xpos + dx, ypos + dy);
}

void ScreenView::switchFullscreen()
{
    if (isFullscreen) {
        // Switch back to windowed mode
        glfwSetWindowMonitor(window, NULL, xpos, ypos, windowedWidth, windowedHeight, GLFW_DONT_CARE);
        width = windowedWidth;
        height = windowedHeight;
        isFullscreen = false;
    }
    else {
        // Switch to fullscreen
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);

        // Store current windowed position and size before switching
        glfwGetWindowPos(window, &xpos, &ypos);
        glfwGetWindowSize(window, &windowedWidth, &windowedHeight);

        glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
        glfwGetWindowSize(window, &width, &height);
        //width = mode->width;
        //height = mode->height;
        isFullscreen = true;
    }
}

void ScreenView::setFullscreen()
{
    isFullscreen = false;
    switchFullscreen();
}
