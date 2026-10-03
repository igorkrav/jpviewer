#include "DicomImage.h"
#include "Parser.h"
#include "ImageFrame.h"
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

        ww = dcm->GetWindowW();
        wc = dcm->GetWindowC();

        return true;
    }

    return false;
}

DicomImage::DicomImage(const wchar_t* filename)
    : Image(filename)
{
}
