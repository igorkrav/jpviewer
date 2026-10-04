#pragma once
#include "Image.h"

class ImageFrame;
class ImageData;
class KParser;

class DicomImage :
    public Image
{
    // Inherited via Image
    int decode() override;
public:

    DicomImage() = default;
    DicomImage(const wchar_t* filename);

protected:
    std::shared_ptr<ImageFrame> frame(int idx);

protected:
    std::unique_ptr<KParser> dcm;
};

