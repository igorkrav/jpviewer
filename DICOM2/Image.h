#pragma once
#include <memory>
#include <string>

#include "Texture.h"
#include <functional>

class Image
{
public:
    Image() = default;
    Image(const wchar_t* filename, bool delay_load = false);
    virtual ~Image() noexcept
    {
        free_buffer();
        if (tx) {
            tx.reset();
        }
    }

    int  open();

    // override in derived classes
    virtual int  decode() = 0;
    virtual bool IsSigned() const { return false; }

    //
    void load_texture();
    const std::unique_ptr<Texture>& get_texture() const noexcept
    { return tx; }

    int is_ready2load() const {
        return
            (get_texture() == nullptr) &&  // texture not loaded yet
            (imgBuf == nullptr) &&         // image buffer not loaded yet
            !filename.empty();             // filename is valid
    }
    int is_loaded() const { return imgBuf != nullptr; }  // image buffer is loaded
    int is_texture() const { return tx != nullptr; }     // texture is loaded
    int get_width() const { return width; }
    int get_height() const { return height; }
    int get_depth() const { return depth; }
    int get_subsamp() const { return subsamp; }
    int get_channels() const { return channels; }
    float getmaxPixValue() const noexcept { return maxPixValue; }
    bool  isBWinverted() const noexcept { return isInverted; }
    unsigned char* get_buffer() const { return imgBuf; }
    int get_buffer_size() const { return imgsize; }
    const std::wstring& get_filename() const { return filename; }
    const std::wstring get_filename_only() const;

    int get_precision() const { return precision; }
    void set_precision(int v) {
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

    float GetWC() const
    {
        if (maxPixValue > 0.0f)
        {
            float maxvalue = (IsSigned()) ?
                (float)((1 << (precision - 2)) - 1) :
                (float)((1 << precision) - 1);
            float _wc = ((float)wc) / maxvalue;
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
            float maxvalue = (IsSigned()) ?
                (float)((1 << (precision - 2)) - 1) :
                (float)((1 << precision) - 1);

            //float _ww = ( (static_cast<float>(ww)) / maxPixValue);
            float _ww = ( (static_cast<float>(ww)) / maxvalue);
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
    static std::unique_ptr<Image> create(const std::wstring& type, const wchar_t* filename);

    // Registry system details
    using CreatorFunc = std::function<std::unique_ptr<Image>(const wchar_t*)>;
    static bool registerType(const std::wstring& type, CreatorFunc creator);

private:
    static std::unordered_map<std::wstring, CreatorFunc>& getRegistry();

protected:
    // read file into compressedBuf and set compressedSize
    int  load_file();
    void find_min_max();

protected:
    std::unique_ptr<Texture> tx;
    unsigned char* imgBuf;
    int imgsize = 0;

    // compressed data
    long compressedSize = 0;
    unsigned char* compressedBuf = nullptr;

    std::wstring filename;
    int width = 0;
    int height = 0;
    int subsamp = 0;
    int depth = 4;
    int channels = 0;       // number of color channels (RGBA - 4)
    int precision = 8;  // 8bit usualy if not stated otherwise
    float maxPixValue = 256.f;
    bool isInverted = false;    // inverted BW

    int ww = 256;
    int wc = 127;
    
    // Load time measurement in milliseconds
    long long openDurationMs = 0;
};

