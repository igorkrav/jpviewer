/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#pragma once
#include <memory>
#include <string>
#include <vector>

class Texture;

class jpegImage
{
public:
    jpegImage(const wchar_t* filename, bool delay_load = false);
    virtual ~jpegImage();

    void load_texture();
    const std::unique_ptr<Texture>& get_texture() const;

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
    int get_subsamp() const { return subsamp; }
    int get_channels() const { return channels; }
    float getmaxPixValue() const noexcept {return maxPixValue;}
    bool  isBWinverted() const noexcept { return isInverted; }
    unsigned char* get_buffer() const { return imgBuf; }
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
    void detect_and_load();

    float GetWC() const
    {
        if (maxPixValue > 0.0f)
        {
            float _wc = ((float)wc) / maxPixValue;
            if (_wc < 1.f)
                return _wc;
        }
        //((GLfloat)m_wc)/m_maxPixValue;
        return 0.5f;
    }

    float GetWW() const {
        if (maxPixValue > 0.0f)
        {
            //GLfloat a_ww = (m_max - m_min) + 1.0f;
            float _ww = ((float)ww) / maxPixValue;
            if (_ww <= 1.f)
                return _ww;
        }
        //((GLfloat)m_wc)/m_maxPixValue;
        return 1.f;
    }


protected:
    int decode_jxl();

    int load_jpeg();
    void load_jxl();
    void load_dicom();

    // read file into jpegBuf and set jpegSize
    int  load_file();

protected:
    std::unique_ptr<Texture> tx;
    //std::vector<unsigned char> imageData;
    unsigned char* imgBuf;

    long jpegSize;
    unsigned char* jpegBuf;
    std::wstring filename;
    int width;
    int height;
    int subsamp;
    int depth = 4;
    int channels;       // number of color channels (RGBA - 4)
    int precision = 8;  // 8bit usualy if not stated otherwise
    float maxPixValue = 256.f;
    bool isInverted = false;    // inverted BW

    int ww = 256;
    int wc = 127;
};

