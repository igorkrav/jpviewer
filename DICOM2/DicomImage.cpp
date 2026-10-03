#include "DicomImage.h"
#include "Parser.h"
#include "ImageFrame.h"
#include "ImageData.h"
#include "ctools.h"

int DicomImage::decode()
{
    std::string fname = wstring_to_string(filename);

    std::unique_ptr<KParser> dcm = std::make_unique<KParser>(fname.c_str());
    if (dcm->Parse() <= 0)
        return false;

    if (!dcm->IsImage()) {
        return false;
    }

    // move ImageData from parser to DicomImage
    // the parser will be deleted after this function returns,
    // so we need to take ownership of the ImageData
    // 
    imageData = std::move(dcm->getImageData());

    auto frame = imageData->frame(0);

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

        ww = dcm->GetWindowW();
        wc = dcm->GetWindowC();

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

std::shared_ptr<ImageFrame> DicomImage::frame(int idx)
{
    if (imageData != nullptr) {
        auto fr = imageData->frame(idx);
        if (fr != nullptr) {
            return (fr);// imageData->frame(idx));
        }
    }
    return nullptr;
}
