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
    jpegImage();
    jpegImage(const wchar_t* filename, bool delay_load = false);
    virtual ~jpegImage();

    int decode() override;
    int readOrientation() override;

    const wchar_t* getType() const noexcept override
    {
        return (const wchar_t*) imageType;
    }

    unsigned char* decompress_jpeg(
        const unsigned char* jpegBuf,
        unsigned long jpegSize);

protected:
    static const wchar_t imageType[];

public:

};

