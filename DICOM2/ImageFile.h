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
    int getChannels() const noexcept { return channels; }
    int getDepth()  const noexcept {
        return depth;
    }
    int getPrecision()  const noexcept
    {
        return precision;
    }
    unsigned short getMax() const noexcept { return max; }
    unsigned short getMin() const noexcept { return min; }
    unsigned short getWWidth() const noexcept { return (max-min); }
    unsigned short getWCenter() const noexcept { return (max - min)/2; }

protected:
    int width = 0;
    int height = 0;
    int precision = 0;
    int depth = 0;      // 
    int buf_size = 0;
    int channels = 0;
    unsigned short max = 0;
    unsigned short min = 0xffff;
    unsigned char* dstBuf = nullptr;
};

