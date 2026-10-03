#pragma once
#include "Image.h"
class DicomImage :
    public Image
{
    // Inherited via Image
    int decode() override;
public:

    DicomImage() = default;
    DicomImage(const wchar_t* filename);

};

