/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#include "ScreenModel.h"
#include "jpegImage.h"
#include "file_list.h"
#include "ctools.h"
#include "Image.h"
#include <iostream>
#include <queue>
#include <cmath>
#include <chrono>

static void OpenImage(std::unique_ptr<Image>& img)
{
    if (img && img->is_ready2load()) {
        auto start = std::chrono::high_resolution_clock::now();
        img->open();
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        // Save duration to Image object
        img->setOpenDurationMs(duration.count());
        
        // Log the result
        std::wcout << L"Image open time: " << img->getOpenDurationMs() << L" ms" << std::endl;
    }
}

ScreenModel::ScreenModel(int windowWidth, int windowHeight, const wchar_t* directory)
    : scale0(0.0f)
    , scale(1.0f)
    , posx(0.f)
    , posy(0.f)
    , windowWidth(windowWidth)
    , windowHeight(windowHeight)
    , windowAspect(1.0f)
    , imageAspect(1.0f)
    , jpeg(nullptr)
    , files(nullptr)
    , m_running(true)
    , image_ready(false)
{
    files = std::make_unique<file_list>();
    files->load_from_directory(directory);

    if (files->get_count() > 0) {
        std::wstring ext = std::filesystem::path(files->get_current()).extension().wstring();
        jpeg = Image::create(ext, files->get_current());
        //    std::make_unique<jpegImage>(files->get_current());
        if (jpeg && jpeg->is_ready2load()) {
            OpenImage(jpeg);
        }
    }

    // Start background loading thread
    loadingThread = std::thread(&ScreenModel::loadJpegThread, this);
}

ScreenModel::~ScreenModel()
{
    shutdown();
}

void ScreenModel::shutdown()
{
    m_running = false;
    m_cv.notify_one();
    if (loadingThread.joinable()) {
        loadingThread.join();
    }
    if (jpeg) jpeg->free_buffer();
    if (files) files.reset();
}

int ScreenModel::getImageCount() const
{
    return files ? files->get_total_files() : 0;
}

int ScreenModel::getCurrentImageIndex() const
{
    return files ? files->get_current_index() : -1;
}

bool ScreenModel::zoomIn()
{
    if (scale > 10.f) return false;
    scale += 0.1f;
    clampPosition();
    return true;
}

bool ScreenModel::zoomOut()
{
    if (scale < 0.1f) return false;
    scale -= 0.1f;
    clampPosition();
    return true;
}

void ScreenModel::pan(float dx, float dy)
{
    posx += dx;

    // don't allow panning beyond the image boundaries
    if (posy + dy > getMaxBottom())
        posy = getMaxBottom();
    else
        if (posy + dy < getMaxTop())
            posy = getMaxTop();
        else
        {
            posy += dy;
        }

    clampPosition();
}

void ScreenModel::setPositionY(float y)
{
    posy = y;
    clampPosition();
}

void ScreenModel::setPositionX(float x)
{
    posx = x;
    clampPosition();
}

void ScreenModel::reset()
{
    posy = posx = 0;
    scale = 1.0f;
    stateMatrix = Matrix2::Identity();
    updateViewport(windowWidth, windowHeight, jpeg->get_width(), jpeg->get_height());
}

void ScreenModel::nextImage(bool force)
{
    updateImage(1, force);
}

void ScreenModel::previousImage(bool force)
{
    updateImage(-1, force);
}

void ScreenModel::updateViewport(int windowWidth, int windowHeight, int imageWidth, int imageHeight)
{
    if (imageHeight <= 0.f || imageWidth <= 0.f) return;
    this->windowWidth = windowWidth;
    this->windowHeight = windowHeight;

    float m00 = stateMatrix.Get(0, 0);

    // Check if rotated (m00 close to 0 means 90 or 270 degree rotation)
    // switch width&height
    if (fabsf(m00) < 0.5f) {
        int tmp = imageWidth;
        imageWidth = imageHeight;
        imageHeight = tmp;
    }

    imageAspect = (float)imageWidth / (float)imageHeight;
    windowAspect = (float)windowWidth / (float)windowHeight;

    int vpWidth(0), vpHeight(0);

    if (windowAspect > imageAspect) {
        // Window is wider than the image -> Pillarbox (bars on left/right)
        vpHeight = windowHeight;
        vpWidth = (int)(windowHeight * imageAspect);
    }
    else {
        // Window is taller than the image -> Letterbox (bars on top/bottom)
        vpWidth = windowWidth;
        vpHeight = (int)(windowWidth / imageAspect);
    }

    float scaleX = (float)vpWidth / (float)imageWidth;
    float scaleY = (float)vpHeight / (float)imageHeight;

    scale0 = scaleX < scaleY ? scaleX : scaleY;

    clampPosition();
}

float ScreenModel::getMaxLeft() const
{
    // To implement: Calculate the maximum left position based on the current scale and window dimensions
    return 0.f;
}

float ScreenModel::getMaxRight() const
{
    // To implement: Calculate the maximum right position based on the current scale and window dimensions
    return 0.f;
}

float ScreenModel::getMaxTop() const
{
    if (jpeg == nullptr) return 0.f;
    float h = jpeg->get_height() * scale0;
    auto mt = (1.f - (h * scale) / windowHeight);
    if (mt < 0.f) return mt;

    return 0.f;
}

float ScreenModel::getMaxBottom() const
{
    if (jpeg == nullptr) return 0.f;
    float h = jpeg->get_height() * scale0;
    auto mt = (h * scale) / windowHeight - 1.f;
    if (mt > 0.f) return mt;

    return 0.f;
}

void ScreenModel::loadJpegThread()
{
    while (true) {
        {
            std::unique_lock<std::mutex> lk(cacheMutex);
            m_cv.wait(lk);

            // Check if the thread should exit
            if (!m_running) return;

            // Load jpeg images in the cache
            for (auto& [idx, jpegPtr] : jpegCache) {
                if (!m_running) return;
                if (jpegPtr && jpegPtr->is_ready2load()) {
                    OpenImage(jpegPtr);
                }
            }
        }
    }
}

void ScreenModel::updateImage(int step, bool force)
{
    if (!files) return;

    int idx = files->get_current_index();
    int idx_next = idx + step;
    //if (idx_next < 0 || idx_next >= files->get_total_files()) return;

    // Update current index
    if (step > 0) {
        files->next(force);
    }
    else {
        files->prev(force);
    }

    // Check if the current image is already in the cache
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        jpegCache.try_emplace(idx, std::move(jpeg));

        auto it = jpegCache.find(idx_next);
        if (it != jpegCache.end()) {
            jpeg = std::move(it->second);
            jpegCache.erase(it);
        }
        else {
            std::wstring ext = std::filesystem::path(files->get_current()).extension().wstring();
            jpeg = Image::create(ext, files->get_current());
            OpenImage(jpeg);
            jpeg->open();
        }
    }
    image_ready = false;

    // Reset position when loading new image
    posx = posy = 0;
    scale = 1.0f;

    if (jpeg && (jpeg->is_loaded() || jpeg->is_texture())) {
        updateViewport(windowWidth, windowHeight, jpeg->get_width(), jpeg->get_height());
    }

    // Manage cache size
    {
        std::unique_lock<std::mutex> lk(cacheMutex);
        if (jpegCache.size() > 5) {
            std::queue<int> keysToRemove;
            for (const auto& [cacheIdx, jpegPtr] : jpegCache) {
                if (std::abs(files->get_current_index() - cacheIdx) > 2) {
                    keysToRemove.push(cacheIdx);
                }
            }
            while (!keysToRemove.empty()) {
                jpegCache.erase(keysToRemove.front());
                keysToRemove.pop();
            }
        }
    }

    // Preload the next image
    scheduleJpeg(idx_next + step);
}

void ScreenModel::scheduleJpeg(int idx)
{
    if (!files || idx < 0 || idx >= files->get_total_files()) return;

    bool notify = false;
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto it = jpegCache.find(idx);

        if (it == jpegCache.end()) {
            std::wstring ext = std::filesystem::path(files->get_file(idx)).extension().wstring();
            jpegCache.try_emplace(idx, Image::create(ext, files->get_file(idx)));
            notify = true;
        }
    }

    if (notify) {
        std::lock_guard<std::mutex> lock(cacheMutex);
        m_cv.notify_one();
    }
}

void ScreenModel::clampPosition()
{
    if (jpeg == nullptr) return;

    float scalex = scale;
    float scaley = scale;

    if (windowAspect > imageAspect) {
        // Window is wider than the image -> Pillarbox
        scalex = scale / windowAspect * imageAspect;
    }
    else {
        scaley = scale * windowAspect / imageAspect;
    }

    // Clamp vertical position
    if (posy - scaley > 1.0f) posy = 1.0f + scaley;
    if (posy + scaley < -1.0f) posy = -1.0f - scaley;

    // Clamp horizontal position
    if (posx - scalex > 1.0f) posx = 1.0f + scalex;
    if (posx + scalex < -1.0f) posx = -1.0f - scalex;
}

void ScreenModel::fit2width()
{
    // Fit to window width
    const auto* jpeg = getCurrentImage();
    if (jpeg) {
        float w = jpeg->get_width() * getScale0();
        float newScale = windowWidth / w;
        setScale(newScale);

        setPositionX(0);
    }
}

void ScreenModel::fit2height()
{
    // Fit to window height
    const auto* jpeg = getCurrentImage();
    if (jpeg) {
        float h = jpeg->get_height() * getScale0();
        float newScale = windowHeight / h;
        setScale(newScale);

        // Pan to top
        setPositionX(0);
        setPositionY(getMaxTop());
    }
}

void ScreenModel::switchHelp()
{
    isHelp = !isHelp;
}

void ScreenModel::flipVertical()
{
    stateMatrix = Matrix2::FlipVertical() * stateMatrix;
//    int effWidth, effHeight;
//    getEffectiveImageDimensions(effWidth, effHeight);
    updateViewport(windowWidth, windowHeight, jpeg->get_width(), jpeg->get_height());
}

void ScreenModel::flipHorizontal()
{
    stateMatrix = Matrix2::FlipHorizontal() * stateMatrix;
//    int effWidth, effHeight;
//    getEffectiveImageDimensions(effWidth, effHeight);
    updateViewport(windowWidth, windowHeight, jpeg->get_width(), jpeg->get_height());
}

void ScreenModel::rotateCounterClockwise90()
{
    stateMatrix = Matrix2::RotateCounterClockwise90() * stateMatrix;
//    int effWidth, effHeight;
//    getEffectiveImageDimensions(effWidth, effHeight);
    updateViewport(windowWidth, windowHeight, jpeg->get_width(), jpeg->get_height());
}

void ScreenModel::rotateClockwise90()
{
    stateMatrix = Matrix2::RotateClockwise90() * stateMatrix;
//    int effWidth, effHeight;
 //   getEffectiveImageDimensions(effWidth, effHeight);
   updateViewport(windowWidth, windowHeight, jpeg->get_width(), jpeg->get_height());
}

void ScreenModel::setHelp(bool on)
{
    isHelp = on;
}
void ScreenModel::getEffectiveImageDimensions(int& effectiveWidth, int& effectiveHeight) const {
    // Get rotation state from matrix
    // If matrix[0] is ~0 and matrix[2] is ~±1, we're rotated 90 or 270 degrees
    float m00 = stateMatrix.Get(0, 0);

    // Check if rotated (m00 close to 0 means 90 or 270 degree rotation)
    if (fabsf(m00) < 0.5f) {
        // Rotated 90 or 270 degrees - swap dimensions
        effectiveWidth = jpeg->get_height();
        effectiveHeight = jpeg->get_width();
    }
    else {
        // No rotation or 180 degrees - keep original dimensions
        effectiveWidth = jpeg->get_width();
        effectiveHeight = jpeg->get_height();
    }
}
