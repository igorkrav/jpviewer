#include "Image.h"
/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#include <stdio.h>
#include <stdlib.h>

#include <iostream>
#include <fstream>
#include <vector>
#include <cstddef>
#include <filesystem>
#include <cstring> 
#include <memory.h>
#include <memory>

#include <turbojpeg.h>

#include "jpegImage.h"
#include "Texture.h"
#include "ctools.h"
//#include <ImageFile.h>

const wchar_t jpegImage::imageType[] = L".jpeg";

 // MAGIC STEP: Self-registration via a global static variable.
 // This executes before main() runs, registering the "jpeg" keyword.
static bool jpgRegistered = Image::registerType(L".jpeg", [](const wchar_t* filename) {
    return std::make_unique<jpegImage>(filename, true);
    });
static bool jpegRegistered = Image::registerType(L".jpg", [](const wchar_t* filename) {
    return std::make_unique<jpegImage>(filename, true);
    });

jpegImage::jpegImage()
    : Image()
{
}

jpegImage::jpegImage(const wchar_t* _filename, bool delay_load)
    : Image(_filename, delay_load)
{
}

jpegImage::~jpegImage()
{
}

int jpegImage::decode()
{
    const unsigned char* buf = decompress_jpeg(
        compressedBuf,
        compressedSize);

    if (buf != nullptr) {
        // the buffer will be converted to float in the range [0, 1] for OpenGL texture
        // in 12bit case the value range is [0.0, 0.0625], so we need to scale it to [0.0, 1.0] by multiplying by 16.0 
        // or we can set the window width and center accordingly to display the image correctly
        if (precision == 12) {
            ww = static_cast<int>(maxPixValue + 1.0f) / 16;
        }
        else {
            ww = static_cast<int>(maxPixValue + 1.0f);
        }
        wc = ww / 2;
        //width = jp->getWidth();
        //height = jp->getHeight();
        //channels = jp->getChannels();
        //set_precision(jp->getPrecision());
        //depth = jp->getDepth();
        //ww = jp->getWWidth();
        //wc = jp->getWCenter();

        //imgBuf = (unsigned char*)malloc(width * height * depth);
        //if (imgBuf) {
        //    memcpy(imgBuf, buf, jp->getBufferSize());
        //}

        return 1;
    }

    isError = true;
    return 0;
}

int jpegImage::readOrientation()
{
    if (!compressedBuf) return 1;
    const unsigned char* data = compressedBuf;
    const size_t size = compressedSize;

    if (size < 4 || data[0] != 0xFF || data[1] != 0xD8) return 1; // Not a valid JPEG

    size_t i = 2;
    while (i < size - 1) {
        if (data[i] == 0xFF && data[i + 1] == 0xE1) { // Found APP1 Marker (EXIF)
            size_t app1_len = (data[i + 2] << 8) | data[i + 3];
            size_t exif_start = i + 4;

            // Verify EXIF Header Content ("Exif\0\0")
            if (exif_start + 6 < size && std::memcmp(&data[exif_start], "Exif\0\0", 6) == 0) {
                size_t tiff_start = exif_start + 6;

                // Determine Endianness
                bool bigEndian = (data[tiff_start] == 0x4D);
                auto read16 = [&](size_t offset) -> uint16_t {
                    return bigEndian ? (data[offset] << 8) | data[offset + 1] : data[offset] | (data[offset + 1] << 8);
                    };
                auto read32 = [&](size_t offset) -> uint32_t {
                    return bigEndian ? (static_cast<uint32_t>(data[offset]) << 24) | (data[offset + 1] << 16) | (data[offset + 2] << 8) | data[offset + 3]
                        : data[offset] | (data[offset + 1] << 8) | (data[offset + 2] << 16) | (static_cast<uint32_t>(data[offset + 3]) << 24);
                    };

                size_t idf0_offset = tiff_start + read32(tiff_start + 4);
                if (idf0_offset + 2 < size) {
                    uint16_t num_entries = read16(idf0_offset);
                    size_t entry_ptr = idf0_offset + 2;

                    for (uint16_t e = 0; e < num_entries; ++e) {
                        if (entry_ptr + 12 > size) break;
                        uint16_t tag = read16(entry_ptr);
                        if (tag == 0x0112) { // 0x0112 is the Orientation Tag
                            return read16(entry_ptr + 8); // Return tag value (1-8)
                        }
                        entry_ptr += 12;
                    }
                }
            }
            i += app1_len + 2;
        }
        else if (data[i] == 0xFF && data[i + 1] == 0xDA) {
            break; // SOS Marker reached, metadata area ended
        }
        else {
            i++;
        }
    }
    return 1; // Default fallback
}

unsigned char* jpegImage::decompress_jpeg(
    const unsigned char* jpegBuf,
    unsigned long jpegSize)
{
    // 1. Initialize the modern instance handle
    tjhandle handle = tj3Init(TJINIT_DECOMPRESS);
    if (handle == nullptr) {
        return nullptr;
    }

    // 2. Read the image header to find out the precision and dimensions
    if (tj3DecompressHeader(handle, jpegBuf, jpegSize)) {
        std::cout << wstring_to_string(filename.c_str()) << "\n";
        std::cout << tj3GetErrorStr(handle) << "\n";
        tj3Destroy(handle);
        return nullptr;
    }

    width = tj3Get(handle, TJPARAM::TJPARAM_JPEGWIDTH);
    height = tj3Get(handle, TJPARAM::TJPARAM_JPEGHEIGHT);
    precision = tj3Get(handle, TJPARAM_PRECISION); // Returns 8 or 12
    const TJCS clr_space = static_cast<TJCS>(tj3Get(handle, TJPARAM_COLORSPACE));
    TJPF format = TJPF_RGBA;

    if (clr_space == TJCS_GRAY) {
        // one component image - grayscale
        if (precision > 8)
            depth = 2;
        else
            depth = 1;
        format = TJPF_GRAY;
        channels = 1;
    }
    else {
        // 4 components - RGBA
        channels = 4;
        depth = 4;
    }

    printf("Image dimensions: %dx%d (%d-bit) c-space %d\n", width, height, precision, depth);

    if (imgBuf) {
        delete[] imgBuf;
        imgBuf = nullptr;
    }
    int res = 0;

    switch (precision) {
    case 8: {
        // Standard 8-bit flow
        imgsize = width * height * depth;
        imgBuf = new unsigned char[imgsize]; // RGB
        res = tj3Decompress8(handle, jpegBuf, jpegSize, imgBuf, 0, format);
        maxPixValue = 255.0f;
    }
          break;
    case 12: {
        // 12-bit flow: Requires a 16-bit destination array (short)
        imgsize = width * height * depth;
        imgBuf = new unsigned char[imgsize]; // RGB
        maxPixValue = 4095.0f;

        res = tj3Decompress12(handle, jpegBuf, jpegSize,
            reinterpret_cast<short*>(imgBuf), 0, format);
    }
           break;
    case 16:
        // 16-bit flow: Requires a 16-bit destination array (short)
        imgsize = width * height * depth;
        imgBuf = new unsigned char[imgsize]; // RGB
        maxPixValue = 65535.0f;

        res = tj3Decompress16(handle, jpegBuf, jpegSize,
            reinterpret_cast<unsigned short*>(imgBuf), 0, format);

        break;
    }

    // 3. Clean up
    tj3Destroy(handle);

    if (res) {
        delete[] imgBuf;
        imgBuf = nullptr;
        imgsize = 0;
    }

    return imgBuf;
}
