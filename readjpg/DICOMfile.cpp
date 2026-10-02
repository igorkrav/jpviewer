#include <memory>
#include "DICOMfile.h"
#include "Parser.h"
#include "ImageFrame.h"
#include "strconv.h"
#include "memory.h"

DICOMfile::DICOMfile(const char* filename)
    :fname(filename)
{
}

DICOMfile::DICOMfile(const wchar_t* filename)
{
    fname = wstring_to_string(filename);
}

bool DICOMfile::decode()
{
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
        length = frame->length();
        componentSize = frame->precision();
        isInverted = dcm->isBWinverted();

        buffer = std::make_unique<char[]>(length);
        memcpy(buffer.get(), frame->getBuffer(), frame->length());

        ww = dcm->GetWindowW();
        wc = dcm->GetWindowC();

        return true;
    }

    return false;
}
