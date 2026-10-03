#pragma once
#include "Image.h"
class jxlImage :
    public Image
{
public:
    jxlImage(const wchar_t* filename);

    int decode() override;
private:
    int decode_jxl();
};

