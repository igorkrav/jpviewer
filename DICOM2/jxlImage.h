#pragma once
#include "Image.h"
class jxlImage :
    public Image
{
public:
    jxlImage(const wchar_t* filename);

    int decode() override;
    const wchar_t* getType() const noexcept override
    {
        return (const wchar_t*)imageType;
    }
protected:
    static const wchar_t imageType[];

private:
    int decode_jxl();
};

