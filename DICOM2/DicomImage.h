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
    const wchar_t* getType() const noexcept override
    {
        return (const wchar_t*)imageType;
    }
public:

    DicomImage() = default;
    DicomImage(const wchar_t* filename);

    // DICOM properties
    bool GetIsSigned() const noexcept;
    std::unique_ptr<ImageData>& getImageData();

protected:
    std::shared_ptr<ImageFrame> frame(int idx);
    std::unique_ptr<KParser> dcm;
    static const wchar_t imageType[];
};

