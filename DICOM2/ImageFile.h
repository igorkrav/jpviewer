#pragma once
#include <memory>

class ImageFile
{
public:
    ImageFile() = default;

    ImageFile(int width, int height, int precision) noexcept
        : width(width), height(height), precision(precision)
    {
    }
    ~ImageFile() noexcept {
        if (dstBuf) {
            delete[] dstBuf;
            dstBuf = nullptr;
        }
    }

    unsigned char* decompress_jpeg(const unsigned char* jpegBuf, unsigned long jpegSize);

    int getWidth()  const noexcept { return width; }
    int getHeight() const noexcept {return height; }
    int getBufferSize() const noexcept {return buf_size; }
    int getDepth()  const noexcept {
        return depth;
    }
    int getPrecision()  const noexcept
    {
        return precision;
    }

protected:
    int width = 0;
    int height = 0;
    int precision = 0;
    int depth = 0;      // 
    int buf_size = 0;
    unsigned char* dstBuf = nullptr;
};

