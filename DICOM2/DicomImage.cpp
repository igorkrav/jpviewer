#include <memory.h>
#include "DicomImage.h"
#include "Parser.h"
#include "ImageFrame.h"
#include "ImageData.h"
#include "ctools.h"

const wchar_t DicomImage::imageType[] = L".dcm";

int DicomImage::decode()
{
    std::string fname = wstring_to_string(filename);

    dcm = std::make_unique<KParser>(fname.c_str());
    if (dcm->Parse() <= 0)
        return false;

    if (!dcm->IsImage()) {
        return false;
    }

    auto frame = dcm->frame(0);

    if (frame != nullptr &&
        frame->length() > 0 &&
        frame->getBuffer() != nullptr)
    {
        width = frame->width();
        height = frame->height();
        // !!!!
        channels = frame->components();
        imgsize = frame->length();
        precision = frame->precision();
        isInverted = dcm->isBWinverted();


        imgBuf = new unsigned char[imgsize];
        memcpy(imgBuf, frame->getBuffer(), frame->length());

        find_min_max();

        ww = dcm->GetWindowW();
        wc = dcm->GetWindowC();
        if (ww <= 0) {
            ww = (int)(maxPixValue + 1.0f);
        }
        if (12 == precision)
        {
            ww /= 16;  wc /= 16;
            //ww = 256; wc = 128;
        }

        // check if need to read padding value, smallest and largest values
        // or other windowing parameters from DICOM tags
        // also check if need to read photometric interpretation, planar configuration, etc.
        // For now, we just set maxPixValue based on precision
        // possibly, find min and max pixel values in the image buffer if needed
        maxPixValue = (float)((1 << precision) - 1);

        return true;
    }

    return false;
}

DicomImage::DicomImage(const wchar_t* filename)
    : Image(filename)
{
}

bool DicomImage::GetIsSigned() const noexcept
{
    if (dcm) {
        auto& data = dcm->getImageData();
        if (data) {
            data->getIsSigned();
        }
    }
    return false;
}

std::unique_ptr<ImageData>& DicomImage::getImageData()
{
    if (dcm) {
        auto& data = dcm->getImageData();
        if (data) {
            return data;
        }
    }
    static std::unique_ptr<ImageData> empty_ptr;
    return empty_ptr;
}
