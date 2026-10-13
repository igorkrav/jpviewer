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

static void OpenImage(std::unique_ptr<Image>& img, int idx = 0)
{
    if (img && img->is_ready2load()) {
        auto start = std::chrono::high_resolution_clock::now();
        img->open();
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        // Save duration to Image object
        img->setOpenDurationMs(duration.count());
        
        // Log the result
        std::wcout << L"Image " << idx << " open time : " << img->getOpenDurationMs() << L" ms" << std::endl;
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
    , m_running(true)
    , image_ready(false)
{

    //files = std::make_unique<file_list>();
    //files->load_from_directory(directory);
    storage = std::make_unique<Storage>();

    //if (files->get_count() > 0) {
    //    //std::wstring ext = std::filesystem::path(files->get_current()).extension().wstring();
    //    int idx = files->get_current_index();
    //    jpeg = Image::create(files->get_current());
    //    //    std::make_unique<jpegImage>(files->get_current());
    //    if (jpeg && jpeg->is_ready2load()) {
    //        OpenImage(jpeg, idx);
    //    }
    //}

    // Start background loading thread
    loadingThread = std::thread(&ScreenModel::loadJpegThread, this);

    Notify(StorageWorkItem::open, true, directory);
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
}

void ScreenModel::Notify(StorageWorkItem::Commands cmd, bool flag, const wchar_t* text)
{
    std::lock_guard<std::mutex> lock(cacheMutex);
    storageQueue.push(StorageWorkItem( cmd, flag, text));
    m_cv.notify_one();
}

void ScreenModel::checkImage()
{
    if (storage->getImage() == nullptr) return;
    if (storage->getImage()->get_isNew()) {
        reset();
        storage->getImage()->set_isNew(false);
        image_ready = false;
    }


}

int ScreenModel::getImageCount() const
{
    return storage ? storage->getImageCount() : 0;
}

int ScreenModel::getCurrentImageIndex() const
{
    return storage ? storage->getCurrentImageIndex() : -1;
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
    if (storage->getImage() == nullptr) return;
    posy = posx = 0;
    scale = 1.0f;
    stateMatrix = Matrix2::Identity();
    updateViewport(
        windowWidth,
        windowHeight, 
        storage->getImage()->get_width(),
        storage->getImage()->get_height());
}

void ScreenModel::nextImage(bool force)
{
    Notify(StorageWorkItem::next, force, L"");
}

void ScreenModel::previousImage(bool force)
{
    Notify(StorageWorkItem::prev, force, L"");
}

void ScreenModel::updateViewport()
{
    if (storage->getImage() == nullptr) return;
    updateViewport(
        windowWidth,
        windowHeight,
        storage->getImage()->get_width(),
        storage->getImage()->get_height());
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
    if (storage->getImage() == nullptr) return 0.f;
    float h = storage->getImage()->get_height() * scale0;
    auto mt = (1.f - (h * scale) / windowHeight);
    if (mt < 0.f) return mt;

    return 0.f;
}

float ScreenModel::getMaxBottom() const
{
    if (storage->getImage() == nullptr) return 0.f;
    float h = storage->getImage()->get_height() * scale0;
    auto mt = (h * scale) / windowHeight - 1.f;
    if (mt > 0.f) return mt;

    return 0.f;
}

void ScreenModel::loadJpegThread()
{
    while (true) {
        {
            std::unique_lock<std::mutex> lk(cacheMutex);
            if (storageQueue.empty()) {
                m_cv.wait(lk);
            }
            // Check if the thread should exit
            if (!m_running) return;

            while (!storageQueue.empty()) {

                StorageWorkItem item = storageQueue.front();
                storageQueue.pop();
                if (!storage->Process(item))
                    return;
                if (!m_running) return;
            }


            // Load jpeg images in the cache
//            for (auto& [idx, jpegPtr] : jpegCache) {
//                if (!m_running) return;
//                if (jpegPtr && jpegPtr->is_ready2load()) {
//// DEBUG
////std::this_thread::sleep_for(std::chrono::seconds(200));
//                    OpenImage(jpegPtr, idx);
//
//                }
//            }
        }
    }
}

void ScreenModel::scheduleJpeg(int idx)
{
    //if (!files || idx < 0 || idx >= files->get_total_files()) return;

    //bool notify = false;
    //{
    //    std::lock_guard<std::mutex> lock(cacheMutex);
    //    auto it = jpegCache.find(idx);

    //    if (it == jpegCache.end()) {
    //        //std::wstring ext = std::filesystem::path(files->get_file(idx)).extension().wstring();
    //        jpegCache.try_emplace(idx, Image::create(files->get_file(idx)));
    //        notify = true;
    //    }
    //}

    //if (notify) {
    //    std::lock_guard<std::mutex> lock(cacheMutex);
    //    m_cv.notify_one();
    //}
}

void ScreenModel::clampPosition()
{
    if (storage->getImage() == nullptr) return;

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
    if (!storage->getImage()) return;
    stateMatrix = Matrix2::FlipVertical() * stateMatrix;
//    int effWidth, effHeight;
//    getEffectiveImageDimensions(effWidth, effHeight);
    updateViewport(
        windowWidth, 
        windowHeight,
        storage->getImage()->get_width(),
        storage->getImage()->get_height());
}

void ScreenModel::flipHorizontal()
{
    if (!storage->getImage()) return;
    stateMatrix = Matrix2::FlipHorizontal() * stateMatrix;
//    int effWidth, effHeight;
//    getEffectiveImageDimensions(effWidth, effHeight);
    updateViewport(
        windowWidth,
        windowHeight,
        storage->getImage()->get_width(),
        storage->getImage()->get_height());
}

void ScreenModel::rotateCounterClockwise90()
{
    if (!storage->getImage()) return;
    stateMatrix = Matrix2::RotateCounterClockwise90() * stateMatrix;
//    int effWidth, effHeight;
//    getEffectiveImageDimensions(effWidth, effHeight);
    updateViewport(
        windowWidth,
        windowHeight,
        storage->getImage()->get_width(),
        storage->getImage()->get_height());
}

void ScreenModel::rotateClockwise90()
{
    if (!storage->getImage()) return;
    stateMatrix = Matrix2::RotateClockwise90() * stateMatrix;
//    int effWidth, effHeight;
 //   getEffectiveImageDimensions(effWidth, effHeight);
    updateViewport(
        windowWidth,
        windowHeight,
        storage->getImage()->get_width(),
        storage->getImage()->get_height());
}

void ScreenModel::setHelp(bool on)
{
    isHelp = on;
}
void ScreenModel::getEffectiveImageDimensions(int& effectiveWidth, int& effectiveHeight) const {
    if (!storage->getImage()) return;
    // Get rotation state from matrix
    // If matrix[0] is ~0 and matrix[2] is ~±1, we're rotated 90 or 270 degrees
    float m00 = stateMatrix.Get(0, 0);

    // Check if rotated (m00 close to 0 means 90 or 270 degree rotation)
    if (fabsf(m00) < 0.5f) {
        // Rotated 90 or 270 degrees - swap dimensions
        effectiveWidth = storage->getImage()->get_height();
        effectiveHeight = storage->getImage()->get_width();
    }
    else {
        // No rotation or 180 degrees - keep original dimensions
        effectiveWidth = storage->getImage()->get_width();
        effectiveHeight = storage->getImage()->get_height();
    }
}
