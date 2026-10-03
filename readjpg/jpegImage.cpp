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
#include <memory.h>
#include <memory>

#include <turbojpeg.h>

#include <jxl/decode.h>
#include <jxl/codestream_header.h>
#include <jxl/resizable_parallel_runner.h>
#include <jxl/decode_cxx.h>
#include <jxl/resizable_parallel_runner_cxx.h>

#include "jpegImage.h"
#include "Texture.h"
#include "DICOMfile.h"
#include <ImageFile.h>

 // MAGIC STEP: Self-registration via a global static variable.
 // This executes before main() runs, registering the "jpeg" keyword.
static bool jpgRegistered = Image::registerType(L".jpeg", [](const wchar_t* filename) {
    return std::make_unique<jpegImage>(filename, true);
    });
static bool jpegRegistered = Image::registerType(L".jpg", [](const wchar_t* filename) {
    return std::make_unique<jpegImage>(filename, true);
    });

jpegImage::jpegImage(const wchar_t* _filename, bool delay_load)
    : Image(_filename, delay_load)
{
}

jpegImage::~jpegImage()
{
}

void jpegImage::detect_and_load()
{
    // Get file extension
    std::filesystem::path filePath( filename);
    std::wstring ext = filePath.extension().wstring();

    if (ext.empty()) {
        //std::cerr << "Error: File has no extension: " << filePath.string() << std::endl;
        return;
    }

    // Convert to lowercase
    for (wchar_t& c : ext) c = tolower(c);

    if (ext == L".jxl")
    {
        load_jxl();
    }
    else if (ext == L".jpg" || ext == L".jpeg")
    {
        load_jpeg();
    }
    else if (ext == L".dcm" || ext == L".img")
    {
        load_dicom();
    }
    //std::cout << "Loaded image: " << std::filesystem::path(filename).string() << " (" << width << "x" << height << ")" << std::endl;
}

int jpegImage::decode()
{
    unsigned char* buf = decompress_jpeg(
        jpegBuf,
        jpegSize);

    if (buf != nullptr) {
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

    return 1;
}

int jpegImage::load_jpeg()
{
    load_file();

    if (jpegSize <= 0 || jpegBuf == nullptr) {
        free(jpegBuf);
        return 0;
    }
    {
        std::unique_ptr<ImageFile> jp = std::make_unique<ImageFile>();
        unsigned char* buf = jp->decompress_jpeg(
            jpegBuf,
            jpegSize);
        if (buf != nullptr) {
            width = jp->getWidth();
            height = jp->getHeight();
            channels = jp->getChannels();
            set_precision(jp->getPrecision());
            depth = jp->getDepth();
            ww = jp->getWWidth();
            wc = jp->getWCenter();

            imgBuf = (unsigned char*)malloc(width * height * depth);
            if (imgBuf) {
                memcpy(imgBuf, buf, jp->getBufferSize());
            }

            return 1;
        }
    }

    return 0;
}

void jpegImage::load_jxl()
{

    load_file();

    if (jpegSize <= 0 || jpegBuf == nullptr) {
        free(jpegBuf);
        return;
    }

    decode_jxl();
}

void jpegImage::load_dicom()
{
    std::unique_ptr<DICOMfile> dcm = std::make_unique<DICOMfile>(filename.c_str());

    if (dcm->decode()) {
        int size = dcm->getLength();
        if (size > 0) {
            imgBuf = new unsigned char[size];

            memcpy(imgBuf, dcm->getBuffer(), dcm->getLength());
            //std::wstring filename;
            width       = dcm->getWidth();
            height      = dcm->getHeight();
            channels    = dcm->getChannels();
            isInverted  = dcm->isBWinverted();
            ww          = dcm->getWindowW();
            wc          = dcm->getWindowC();
            set_precision( dcm->getComponentSize() );
        }
    }
}

int jpegImage::decode_jxl()
{

    // 1. Create the decoder instance
    auto dec = JxlDecoderMake(nullptr);
    if (!dec) {
        //std::cerr << "JxlDecoderMake failed" << std::endl;
        return 1;
    }

    // 2. Subscribe to the events we care about (Basic Info & Pixel Full Frames)
    if (JXL_DEC_SUCCESS != JxlDecoderSubscribeEvents(dec.get(), JXL_DEC_BASIC_INFO | JXL_DEC_FULL_IMAGE)) {
        //std::cerr << "JxlDecoderSubscribeEvents failed" << std::endl;
        return 1;
    }

    // 3. (Optional) Set up multi-threading for faster decoding
    auto runner = JxlResizableParallelRunnerMake(nullptr);
    if (JXL_DEC_SUCCESS != JxlDecoderSetParallelRunner(dec.get(), JxlResizableParallelRunner, runner.get())) {
        //std::cerr << "JxlDecoderSetParallelRunner failed" << std::endl;
        return 1;
    }

    // Set the input data buffer
    JxlDecoderSetInput(dec.get(), jpegBuf, jpegSize);
    JxlDecoderCloseInput(dec.get());

    // 4. Configure output format (RGBA 8-bit per channel)
    JxlPixelFormat format = {
        .num_channels = 4,
        .data_type = JXL_TYPE_UINT8,
        .endianness = JXL_NATIVE_ENDIAN,
        .align = 0
    };

    JxlBasicInfo info{ 0 };

    // 5. Run the decoding state machine loop
    while (true) {
        JxlDecoderStatus status = JxlDecoderProcessInput(dec.get());

        if (status == JXL_DEC_ERROR) {
            // std::cerr << "Decoder error occurred" << std::endl;
            return 1;
        }
        else if (status == JXL_DEC_NEED_MORE_INPUT) {
            // std::cerr << "Error: Unexpected end of input file" << std::endl;
            return 1;
        }
        else if (status == JXL_DEC_BASIC_INFO) {
            // Retrieve image dimensions
            if (JXL_DEC_SUCCESS != JxlDecoderGetBasicInfo(dec.get(), &info)) {
                //std::cerr << "JxlDecoderGetBasicInfo failed" << std::endl;
                return 1;
            }
            //std::cout << "Image dimensions: " << info.xsize << "x" << info.ysize << std::endl;

            // Adjust parallel runner threads based on image constraints
            JxlResizableParallelRunnerSetThreads(runner.get(), JxlResizableParallelRunnerSuggestThreads(info.xsize, info.ysize));
        }
        else if (status == JXL_DEC_NEED_IMAGE_OUT_BUFFER) {
            // Calculate buffer size needed for raw pixels and allocate it
            size_t buffer_size;
            if (JXL_DEC_SUCCESS != JxlDecoderImageOutBufferSize(dec.get(), &format, &buffer_size)) {
                //std::cerr << "JxlDecoderImageOutBufferSize failed" << std::endl;
                return 1;
            }

            imgBuf = (unsigned char*)malloc(buffer_size);

            // Hand the memory block over to the decoder
            if (JXL_DEC_SUCCESS != JxlDecoderSetImageOutBuffer(
                dec.get(), &format, imgBuf, buffer_size)) {
                //std::cerr << "JxlDecoderSetImageOutBuffer failed" << std::endl;
                return 1;
            }
        }
        else if (status == JXL_DEC_FULL_IMAGE) {
            int a = 0;
            // This frame is fully decoded!
            //std::cout << "Successfully decoded frame to memory buffer (" << pixels.size() << " bytes)." << std::endl;
        }
        else if (status == JXL_DEC_SUCCESS) {
            // Entire decoding process is finished
            break;
        }
    }

    // At this stage, 'pixels' contains the uncompressed RGBA pixel payload
    width = info.xsize;
    height = info.ysize;
    channels = format.num_channels;
    subsamp = 0; // Not applicable for JXL, but set to 0 for consistency

    return 0;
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
        tj3Destroy(handle);
        return nullptr;
    }

    width = tj3Get(handle, TJPARAM::TJPARAM_JPEGWIDTH);
    height = tj3Get(handle, TJPARAM::TJPARAM_JPEGHEIGHT);
    precision = tj3Get(handle, TJPARAM_PRECISION); // Returns 8 or 12
    const TJCS clr_space = (TJCS)tj3Get(handle, TJPARAM_COLORSPACE);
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
    }
          break;
    case 12: {
        // 12-bit flow: Requires a 16-bit destination array (short)
        imgsize = width * height * depth;
        imgBuf = new unsigned char[imgsize]; // RGB

        res = tj3Decompress12(handle, jpegBuf, jpegSize,
            reinterpret_cast<short*>(imgBuf), 0, format);
    }
           break;
    case 16:
        // 16-bit flow: Requires a 16-bit destination array (short)
        imgsize = width * height * depth;
        imgBuf = new unsigned char[imgsize]; // RGB

        res = tj3Decompress16(handle, jpegBuf, jpegSize,
            reinterpret_cast<unsigned short*>(imgBuf), 0, format);

        break;
    }

    // 3. Clean up
    tj3Destroy(handle);

    if (res) {
        delete[] imgBuf;
    }

    return imgBuf;
}
