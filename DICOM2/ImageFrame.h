#pragma once
#include <memory>
enum CompressionType {
    Raw,
    JpegLossy,
    JpegLosless,
    JpegLsLossy,
    JpegLsLosless,
    Jpeg2000lossy,
    Jpeg2000losless,
    RLE,
    None
};

class ImageFrame
{
public:
    ImageFrame() = default;
    ImageFrame(std::unique_ptr<char[]> buffer, int w, int h, int d, int idx = 0) noexcept;

    char* getBuffer() noexcept { return buffer.get(); }
    int length() const noexcept {
        int bytes = 1;
        //if (prec > 8) bytes = 2;
        return w * h * _depth * bytes;
    }
    int width() const  noexcept{ return w; }
    int height() const noexcept { return h; }
    int depth() const  noexcept{ return _depth; } // 
    int index() const  noexcept{ return idx; }
    int precision() const noexcept { return prec; }
    int components() const noexcept { return _components; }

    void setPrecision(int v) noexcept { prec = v;}
    void setComponents(int v) noexcept {
        _components = v;
    }

protected:
    std::unique_ptr<char[]> buffer;
    int w = 0;
    int h = 0;
    int _depth = 0;         // pixel size in bytes
    int prec = 0;           // bits per color - 8, 12, 16
    int _components = 0;    // number of color components
    int idx = 0;

};

