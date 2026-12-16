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
#include <thread>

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

ScreenModel::ScreenModel(int windowWidth, int windowHeight, const wchar_t* directory, int cache_count,
    int ext_filter)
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
    , cache_count(cache_count)
    , ext_filter(ext_filter)
{

    //files = std::make_unique<file_list>();
    //files->load_from_directory(directory);
    storage = std::make_unique<Storage>(directory);

    //if (files->get_count() > 0) {
    //    //std::wstring ext = std::filesystem::path(files->get_current()).extension().wstring();
    //    int idx = files->get_current_index();
    //    jpeg = Image::create(files->get_current());
    //    //    std::make_unique<jpegImage>(files->get_current());
    //    if (jpeg && jpeg->is_ready2load()) {
    //        OpenImage(jpeg, idx);
    //    }
    //}

    // enforce read image before reading dir
    //*
    auto tp = Image::getFileType(directory);
    if (!tp.empty()) {
        std::shared_ptr<Image> img = Image::create(directory);
        if (!img) {
            ;
        }
        else
        {
            storage->OpenImage(img);
            storage->setCurrentImage(img);
        }
    }
    //*/

    // Start background loading thread
    loadingThread = std::thread(&ScreenModel::loadJpegThread, this);

    Notify(StorageWorkItem::open, true, directory, 0);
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

void ScreenModel::Notify(StorageWorkItem::Commands cmd, bool flag, const wchar_t* text, int step)
{
    std::lock_guard<std::mutex> lock(cacheMutex);
    storageQueue.push_back(StorageWorkItem( cmd, flag, text, step));
    m_cv.notify_one();
}

void ScreenModel::checkImage()
{
    if (storage->getImage() == nullptr) return;

    // update view when inage was changed
    if (is_updated()) {
        reset();
        mark_old();
        image_ready = false;
    }
}

bool ScreenModel::isDirRead() const
{
    return storage ? storage->isDirRead() : false;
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
    int orien = jpegTransform::jpegTr_NONE;
    if (!ignoreOrientation)
        orien = storage->getImage()->getOrientation();
    stateMatrix = Matrix2::getInitial(orien);
    updateViewport(
        windowWidth,
        windowHeight, 
        storage->getImage()->get_width(),
        storage->getImage()->get_height());
}

void ScreenModel::nextImage(bool force)
{
// DEBUG
//    std::cout << "Notify\n";

    // switch storage here
    if (storage->next(force)) {
        mark_updated();

        // schedule to check the next image
        Notify(StorageWorkItem::update, true, L"", 1);
    }

    // submit loading if it's not there
    if (isNoImage())
        Notify(StorageWorkItem::update, force, L"", 0);
}

void ScreenModel::previousImage(bool force)
{
    // switch storage here
    if (storage->prev(force)) {
        mark_updated();
        // schedule to check the prev image
        Notify(StorageWorkItem::update, true, L"", -1);
    }

    // submit loading if it's not there
    // submit loading if it's not there
    if (isNoImage())
        Notify(StorageWorkItem::update, force, L"", 0);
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
    float h = storage->getImage()->get_effective_height(stateMatrix.isDimensionSwitched()) * scale0;
    auto mt = (1.f - (h * scale) / windowHeight);
    if (mt < 0.f) return mt;

    return 0.f;
}

float ScreenModel::getMaxBottom() const
{
    if (storage->getImage() == nullptr) return 0.f;
    float h = storage->getImage()->get_effective_height(stateMatrix.isDimensionSwitched()) * scale0;
    auto mt = (h * scale) / windowHeight - 1.f;
    if (mt > 0.f) return mt;

    return 0.f;
}

void ScreenModel::loadJpegThread()
{
    while (true) {
        {
            if (!m_running)
                return;
            {
                std::unique_lock<std::mutex> lk(cacheMutex);
                if (storageQueue.empty()) {
                    m_cv.wait(lk);
                }
                // Check if the thread should exit
                if (!m_running)
                    return;
            }
            // DEBUG
            //std::cout << "  2: start processing\n";
            bool flag = false;
            while (1) {
                // DEBUG
                // Sleep for a short duration to simulate processing time
                // std::this_thread::sleep_for(std::chrono::seconds(60));
                // DEBUG
                StorageWorkItem item;
                {
                    std::unique_lock<std::mutex> lk(cacheMutex);

                    if (storageQueue.empty()) break;
                    item = storageQueue.front();
                    storageQueue.erase(storageQueue.begin());
                }

                if (!storage->Process(item)) {
                    return;
                }
                if (!m_running) return;
            }
        }
            //// DEBUG
////std::this_thread::sleep_for(std::chrono::seconds(200));
    }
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

void ScreenModel::switchShowNames()
{
    isShowNames = !isShowNames;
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

const std::wstring ScreenModel::getFileName(int idx) const
{
    return storage ? storage->getFileName(idx) : std::wstring();
}
