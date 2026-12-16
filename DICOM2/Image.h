#pragma once
#include <memory>
#include <string>

#include "Texture.h"
#include <functional>

/*
* orientation (from jpeg format)
- 1: Normal / Horizontal layout (0 rotation)
- 2: Mirror horizontal
- 3: Rotate 180
- 4: Mirror vertical
- 5: Mirror horizontal + Rotate 270 Clockwise
- 6: Rotate 90 Clockwise
- 7: Mirror horizontal + Rotate 90 Clockwise
- 8: Rotate 270 Clockwise (90 Counter-Clockwise*/

class Image
{
protected:
    // make constructor protected to create the object via class factory only
    Image() = default;
    Image(const wchar_t* filename, bool delay_load = false);

public:
    virtual ~Image()
    {
        if (compressedBuf)
            free(compressedBuf);
        free_buffer();
        if (tx) {
            tx.reset();
        }
    }

    virtual const wchar_t* getType() const = 0;

    int  open();
    int  open(const char* buf, int bufSize);

    // override in derived classes
    virtual int  decode() = 0;
    virtual bool IsSigned() const noexcept { return false; }
    virtual int readOrientation() { return 1; }

    //
    void load_texture();
    const std::unique_ptr<Texture>& get_texture() const noexcept
    { return tx; }

    bool is_noimage() const noexcept {
        return
            (get_texture() == nullptr) &&  // texture not loaded yet
            (imgBuf == nullptr);           // image buffer not loaded yet
    }
    int is_ready2load() const noexcept {
        return
            (get_texture() == nullptr) &&  // texture not loaded yet
            (imgBuf == nullptr) &&         // image buffer not loaded yet
            !filename.empty();             // filename is valid
    }
    // Image object state
    bool is_error() const noexcept { return isError; }
    void set_error(bool v) noexcept { isError = v; }
    int is_loaded()    const noexcept { return is_decoded; } // image RGBA buffer is ready
    int is_texture()   const noexcept { return tx != nullptr; }     // texture is loaded
    int get_width()    const noexcept { return width; }
    int get_height()   const noexcept { return height; }
    // assuming possible rotation, get effective width and height
    int get_effective_width(bool isDimensionSwitched)  const noexcept { return isDimensionSwitched ? height : width; }
    int get_effective_height(bool isDimensionSwitched) const noexcept { return isDimensionSwitched ? width : height; }

    int get_depth()    const noexcept { return depth; }
    int get_subsamp()  const noexcept { return subsamp; }
    int get_channels() const noexcept { return channels; }
    float getmaxPixValue() const noexcept { return maxPixValue; }
    bool isBWinverted() const noexcept { return isInverted; }
    int getOrientation() const noexcept { return orientation; }

    unsigned char* get_buffer() const noexcept { return imgBuf; }
    int get_buffer_size() const noexcept { return imgsize; }
    const std::wstring& get_filename() const noexcept { return filename; }
    const std::wstring get_filename_only() const;

    int get_precision() const noexcept { return precision; }
    void set_precision(int v) noexcept {
        switch (v) {
        case 8:
            maxPixValue = 256.f;
            break;
        case 12:
            // DEBUG
            maxPixValue = (float)(1 << 12) - 1.f;
            //maxPixValue = (float)(1 << 16) - 1.f;
            break;
        case 16:
            maxPixValue = (float)(1 << 16) - 1.f;
            break;
        default:
            maxPixValue = 256.f;
            break;
        }
        precision = v;
    }

    void free_buffer();

    float GetWC() const noexcept
    {
        if (maxPixValue > 0.0f)
        {
            const float maxvalue = (IsSigned()) ?
                (float)((1 << (precision - 2)) - 1) :
                (float)((1 << precision) - 1);
            const float _wc = ((float)wc) / maxvalue;
//            float _wc = ((float)wc) / maxPixValue;
            if (_wc < 1.f)
                return _wc;
        }
        //((GLfloat)m_wc)/m_maxPixValue;
        return 0.5f;
    }

    float GetWW() const noexcept {
        if (maxPixValue > 0.0f)
        {
            //GLfloat a_ww = (m_max - m_min) + 1.0f;
            const float maxvalue = (IsSigned()) ?
                (float)((1 << (precision - 2)) - 1) :
                (float)((1 << precision) - 1);

            //float _ww = ( (static_cast<float>(ww)) / maxPixValue);
            const float _ww = ( (static_cast<float>(ww)) / maxvalue);
            if (_ww <= 1.f)
                return _ww;
        }
        //((GLfloat)m_wc)/m_maxPixValue;
        return 1.f;
    }

    // Load time measurement (milliseconds)
    long long getOpenDurationMs() const noexcept { return openDurationMs; }
    void setOpenDurationMs(long long ms) noexcept { openDurationMs = ms; }

    // Factory signature
    static std::shared_ptr<Image> create(const wchar_t* filename, const wchar_t* type = nullptr);
    static std::wstring getFileType(const wchar_t* filename);

    std::wstring getFileType();

    // Registry system details
    using CreatorFunc = std::function<std::shared_ptr<Image>(const wchar_t*)>;
    static bool registerType(const std::wstring& type, CreatorFunc creator);

private:
    static std::unordered_map<std::wstring, CreatorFunc>& getRegistry();

protected:
    // read file from disk into compressedBuf and set compressedSize
    int  load_file();
    static unsigned char* load_file(const wchar_t* filename, int& size);
    void find_min_max();

protected:
    std::unique_ptr<Texture> tx;
    unsigned char* imgBuf;
    int imgsize = 0;

    // compressed data
    long compressedSize = 0;
    unsigned char* compressedBuf = nullptr;

    std::wstring filename;
    bool is_decoded = false;
    int width = 0;
    int height = 0;
    int subsamp = 0;
    int depth = 4;
    int orientation = 1;
    int channels = 0;       // number of color channels (RGBA - 4)
    int precision = 8;  // 8bit usualy if not stated otherwise
    float maxPixValue = 256.f;
    bool isInverted = false;    // inverted BW
    bool isError = false;    // error when tried to open
    std::wstring    fileType = L"";

    int ww = 256;
    int wc = 127;
    
    // Load time measurement in milliseconds
    long long openDurationMs = 0;
};

