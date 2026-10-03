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

#include "Image.h"

class Texture;

class jpegImage : public Image
{
//protected:
public:
    jpegImage(const wchar_t* filename, bool delay_load = false);
    virtual ~jpegImage();

    void detect_and_load();
    int decode() override;

protected:
    unsigned char* decompress_jpeg(
        const unsigned char* jpegBuf,
        unsigned long jpegSize);

    int decode_jxl();

    int load_jpeg();
    void load_jxl();
    void load_dicom();


protected:
};

