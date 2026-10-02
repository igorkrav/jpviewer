#pragma once
#include <string>

class DICOMfile
{
public:
    DICOMfile() = default;
    DICOMfile(const char* filename);
    DICOMfile(const wchar_t* filename);

    int getWidth() const noexcept { return width; }
    int getHeight() const noexcept { return height; }
    int getChannels() const noexcept { return channels; }
    //int getDepth() const noexcept {return depth;}

    char* getBuffer() { return buffer.get(); }
    int   getLength() const noexcept { return length; }
    int   getComponentSize() const noexcept { return componentSize; }
    bool  isBWinverted() const noexcept { return isInverted; }

    int   getWindowC() const {
        return wc;
    }
    int getWindowW() const {
        return ww;
    }

    bool decode();

protected:
    std::string fname;
    int width    = 0;
    int height   = 0;
    int channels = 0;

    int length = 0;     // pixel buffer length in bytes
    int componentSize = 8;
    bool isInverted = false;    // inverted BW

    // DICOM parameters
    int ww = 256;
    int wc = 127;

    std::unique_ptr<char[]> buffer;
};

