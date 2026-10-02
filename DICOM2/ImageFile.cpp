#include "ImageFile.h"

#include <stdio.h>
#include <stdlib.h>
#include <memory>
#include <turbojpeg.h>
#include <cassert>

unsigned char* ImageFile::decompress_jpeg(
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
        tj3Destroy(handle);
        return nullptr;
    }

    width     = tj3Get(handle, TJPARAM::TJPARAM_JPEGWIDTH);
    height    = tj3Get(handle, TJPARAM::TJPARAM_JPEGHEIGHT);
    precision = tj3Get(handle, TJPARAM_PRECISION); // Returns 8 or 12
    const TJCS clr_space = (TJCS) tj3Get(handle, TJPARAM_COLORSPACE);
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

    if (dstBuf) {
        delete[] dstBuf;
        dstBuf = nullptr;
    }
    int res = 0;

    switch (precision) {
    case 8: {
        // Standard 8-bit flow
        buf_size = width * height * depth;
        dstBuf = new unsigned char[buf_size]; // RGB
        res = tj3Decompress8(handle, jpegBuf, jpegSize, dstBuf, 0, format);
    }
        break;
    case 12: {
        // 12-bit flow: Requires a 16-bit destination array (short)
        buf_size = width * height * depth;
        dstBuf = new unsigned char[buf_size]; // RGB

        int res = tj3Decompress12(handle, jpegBuf, jpegSize,
            reinterpret_cast<short*>(dstBuf), 0, format);
    }
        break;
    case 16:
        // 16-bit flow: Requires a 16-bit destination array (short)
        buf_size = width * height * depth;
        dstBuf = new unsigned char[buf_size]; // RGB

        res = tj3Decompress16(handle, jpegBuf, jpegSize,
            reinterpret_cast<unsigned short*>(dstBuf), 0, format);

        break;
    }
    max = 0;
    min = 0xffff;
    int imax = 0, imin = 0;
    if (precision > 8) {
        unsigned short* b = reinterpret_cast<unsigned short*>(dstBuf);
        for (int i = 0; i < buf_size / 2; ++i) {
            if (b[i] == 0xcdcd) {
                int b = 0;
            }
            if (max < b[i]) {
                (max = b[i]);
                imax = i;
            }
            if (min > b[i]) {
                (min = b[i]);
                imin = i;
            }
        }
        int a = 0;
    }

    // 3. Clean up
    tj3Destroy(handle);

    if (res) {
        delete[] dstBuf;
    }

    return dstBuf;
}
