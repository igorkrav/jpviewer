/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#pragma once
#include <memory>
#include <thread>
#include <map>
#include <mutex>
#include <condition_variable>
#include <queue>
#include "Matrix2.h"
#include "Storage.h"
#include "Image.h"

//class Image;
class file_list;

class ScreenModel
{
public:
    ScreenModel(
        int windowWidth,
        int windowHeight,
        const wchar_t* directory,
        int cache_count,
        int ext_filter
    );
    ~ScreenModel();

    const wchar_t* getStartPath() const
    {
        if (storage)
            return storage->getStartPath();
        return L"";
    }

    const char* getConfigPath() const { return cfg_path.c_str(); }
    void setConfigPath(const char* path) {
        cfg_path = path;
    }

    // State accessors
    float getScale() const { return scale; }
    float getPositionX() const { return posx; }
    float getPositionY() const { return posy; }
    float getScale0() const { return scale0; }
    float getAspectRatio() const { return imageAspect; }
    float getWindowAspectRatio() const { return windowAspect; }

    //const Matrix2& getStateMatrix() const { return stateMatrix; }
    Matrix2& getStateMatrix() { return stateMatrix; }

    void checkImage();
    void setScale(float v) { scale = v; }
    
    Image* getCurrentImage() const {
        if (storage->getImage() == nullptr) return nullptr;
        return storage->getImage().get();
    }
    bool isDirRead() const;
    int getImageCount() const;
    int getCurrentImageIndex() const;
    bool isNoImage() const {
        if (!storage) return true;
        if (!storage->getImage()) return true;
        return storage->getImage()->is_noimage();
    }
    bool isLoading() const {
        if (!storage) return false;
        if (!storage->getImage()) return false;
        // image created in storage
        return true;
    }
    bool isLoaded() const {
        if (!storage) return false;
        if (!storage->getImage()) return false;
        return storage->getImage()->is_loaded();
    }
    bool isError() const {
        if (!storage) return false;
        if (!storage->getImage()) return false;
        return storage->getImage()->is_error();
    }

    // Camera operations
    bool zoomIn();
    bool zoomOut();
    void pan(float dx, float dy);
    void setPositionY(float y);
    void setPositionX(float x);
    void reset();

    void fit2width();
    void fit2height();
    void switchHelp();
    void switchShowNames();

    void flipVertical();
    void flipHorizontal();
    void rotateCounterClockwise90();
    void rotateClockwise90();
    void setHelp(bool on = true);
    void setShowNames(bool on = true) { isShowNames = on; }
    void getEffectiveImageDimensions(int& effectiveWidth, int& effectiveHeight) const;
    bool isModeHelp() const { return isHelp; }
    bool isModeShowNames() const { return isShowNames; }
    
    // Navigation
    void nextImage(bool force);
    void previousImage(bool force);
    
    // Viewport management
    void updateViewport();
    void updateViewport(int windowWidth, int windowHeight, int imageWidth, int imageHeight);
    float getMaxLeft() const;
    float getMaxRight() const;
    float getMaxTop() const;
    float getMaxBottom() const;
    int getWindowWidth() const { return windowWidth; }
    int getWindowHeight() const { return windowHeight; }
    bool isImageReady() const { return image_ready; }
    void setImageReady(bool ready) { image_ready = ready; }
    int getCacheCount() const { return cache_count; }
    int getExtFilter() const { return ext_filter; }
    void setExtFilter(int v) { ext_filter = v; }
    
    // Threading control
    bool isRunning() const { return m_running; }
    void shutdown();

    // model status - image was switched
    bool is_updated() const noexcept { return isUpdated; }  // image reloaded
    void mark_updated() noexcept { isUpdated = true; }
    void mark_old() noexcept { isUpdated = false; }

    const std::wstring getFileName(int idx) const;
    bool isIgnoreOrientation() const { return ignoreOrientation; }
    void setIgnoreOrientation(bool v) { ignoreOrientation = v; }
    void switchIgnoreOrientation() {
        ignoreOrientation = !ignoreOrientation;
        reset();
    }

protected:
    void Notify(StorageWorkItem::Commands cmd,
        bool flag, const wchar_t* text, int step);
    std::shared_ptr<Image> jpeg() { return storage->getImage(); }

private:
    // Display state
    float scale0;
    float scale;
    float posx;
    float posy;
    float windowAspect;
    bool  isHelp = false;
    bool  isShowNames = false;
    bool  ignoreOrientation = false;
  
    float imageAspect;
    
    int windowWidth;
    int windowHeight;
    int cache_count = 10;   // max # loaded images
    int ext_filter = 0;

    std::string cfg_path;

    inline static constexpr std::string_view helpText[] = {
    //"  Viewer controls",
    "Keyboard",
    " Up, Down, Left, Right - scroll image",
    " Shift-Up, Shift-Down, Left, Right - scroll image smoothly",
    " Ctrl-Up    - scroll to image top",
    " Ctrl-Down  - scroll to image bottom",
    " Spacebar   - show next image",
    " Backspace  - show prev image",
    " W          - fit image to window width",
    " H          - fit image to window height",
    " 0          - reload image with default setting",
    " =/+        - zoom in",
    " -          - zoom out",
    " =/+ here   - increase font size",
    " -   here   - decrease font size",
    " ]          - horizontal flip",
    " \\          - vertical flip",
    " R          - rotate clockwise 90 degrees",
    " L          - rotate counter clockwise 90 degrees",
    " I          - ignore saved image orientation",
    " Esc        - exit",
    "",
    "Mouse",
    " Right      - show next image",
    " Left       - show prev image",
    " Scroll     - zoom",
    " Alt-Up, Alt-Down, Alt-Left, Alt-Right - move window"
    };

    // Resources
    std::unique_ptr<Storage> storage;
    std::vector<StorageWorkItem> storageQueue;
    
    // Threading
    std::thread loadingThread;
    std::mutex cacheMutex;
    std::condition_variable m_cv;
    bool m_running;
    bool image_ready;
    bool isUpdated = true;

    Matrix2 stateMatrix = Matrix2::Identity();  // Current transformation state
    
    // Internal methods
    void loadJpegThread();
    void clampPosition();

    public:
        inline static const decltype(helpText)& getHelpText() {
            return helpText;
        }
};