#pragma once
#include <vector>
#include <memory>
#include <string>

#include "ImageFrame.h"
class DicomTree;

class ImageData
{
public:
    ImageData() 
        : planar_confg(0)
        , pixel_repr(0)
        , samples_per_pixel(1)
        , bits_allocated(8)
        , bits_stored(8)
        , high_bit(7)
        , width(0)
        , height(0)
        , wwidth(256)
        , wcenter(127)
        , value_smallest(0)
        , value_largest(255)
        , padding_value(0)
        , isBE(false)
        , isInverted(false)
        , isUsePalette(false)
        , isSigned(false)
        , isPlanes(false)
        , imageCount(0)
        , tree(nullptr)
        , comprType(CompressionType::None)
    {
    }
    ImageData(DicomTree* tree, int imageCount);

    int size() const noexcept { return imageCount; }
    std::shared_ptr <ImageFrame> frame(int = 0);
    std::shared_ptr <ImageFrame> CreateImage(DicomTree* image, int idx);
    CompressionType getComprType();
    bool isBWinverted() const noexcept { return isInverted; }
    bool PaletteInUse() const noexcept { return isUsePalette; }

    void setPhotom_intr       (const char*  v); //  { photom_intr = v; }
    void setPlanar_confg      (uint32_t     v); //  noexcept { planar_confg = v; }
    void setTransf_sntx       (const char*  v) { transf_sntx = v; }
    void setPixel_repr        (uint32_t     v) noexcept
    {
        pixel_repr = v;
        if (1 == pixel_repr) {
            isSigned = true;
        }
    }
    void setSamples_per_pixel (uint32_t     v) noexcept { samples_per_pixel = v; }
    void setBits_allocated    (uint32_t     v) noexcept { bits_allocated = v; }
    void setBits_stored       (uint32_t     v) noexcept { bits_stored = v; }
    void setHigh_bit          (uint32_t     v) noexcept { high_bit = v; }
    void setWidth             (uint32_t     v) noexcept { width = v; }
    void setHeight            (uint32_t     v) noexcept { height = v; }
    // windowing
    void setWWidth            (uint32_t     v) noexcept { wwidth = v; }
    void setWCenter           (uint32_t     v) noexcept { wcenter = v; }
    void setPaddingValue      (uint32_t     v) noexcept { padding_value = v; }
    void setSmallestVal       (uint32_t     v) noexcept { value_smallest = v; }
    void setLargestVal        (uint32_t     v) noexcept { value_largest = v; }

    std::string& getTransf_sntx()             noexcept { return transf_sntx; }
    std::string& getPhotom_intr()             noexcept { return photom_intr; }
    uint32_t     getPlanar_confg()      const noexcept { return planar_confg; }
    uint32_t     getPixel_repr()        const noexcept { return pixel_repr; }
    uint32_t     getSamples_per_pixel() const noexcept { return samples_per_pixel; }
    uint32_t     getBits_allocated()    const noexcept { return bits_allocated; }
    uint32_t     getBits_stored()       const noexcept { return bits_stored; }
    uint32_t     getHigh_bit()          const noexcept { return high_bit; }
    uint32_t     getWidth()             const noexcept { return width; }
    uint32_t     getHeight()            const noexcept { return height; }
    uint32_t     GetPaddingValue()      const noexcept { return padding_value; }
    uint32_t     getSmallestVal()       const noexcept { return value_smallest; }
    uint32_t     getLargestVal()        const noexcept { return value_largest; }
    bool         getIsSigned()          const noexcept { return isSigned; }

    // windowing
    uint32_t     getWWidth()             const noexcept
    {
        const uint32_t ww = value_largest - value_smallest;
        if (ww < wwidth) return ww;
        return wwidth;
    }
    uint32_t     getWCenter()            const noexcept
    {
        const uint32_t ww = value_largest - value_smallest;
        const uint32_t wc = value_smallest + ww/2;
        // if real window smaller than saved - return it's center
        if (ww < wwidth) return wc;
        return wcenter;
    }
    // pixel size in bytes
    uint32_t     getDepth()            const noexcept  // bits per pixel
    {
        return (((bits_allocated-1)/8 + 1)* samples_per_pixel);
    }

protected:
    std::shared_ptr <ImageFrame> CreateJpeg(DicomTree* image, int idx);
    std::shared_ptr <ImageFrame> CreateRaw(DicomTree* image, int idx);
    void ProcessPPV(unsigned char* buf, int len);

protected:
    std::vector<std::shared_ptr<ImageFrame>> frames;
    DicomTree* tree;
    int imageCount;

    // image params
    CompressionType comprType = CompressionType::None;

    std::string transf_sntx;
    std::string photom_intr;
    uint32_t planar_confg;
    uint32_t pixel_repr;
    uint32_t samples_per_pixel;
    uint32_t bits_allocated;
    uint32_t bits_stored;
    uint32_t high_bit;
    uint32_t width;
    uint32_t height;
    uint32_t wwidth;
    uint32_t wcenter;
    uint32_t value_smallest;
    uint32_t value_largest;
    uint32_t padding_value;
    bool     isBE;
    bool     isInverted;
    bool     isUsePalette;
    bool     isSigned;
    bool     isPlanes;  // for color images
                        // false - each pixel has RGB format
                        // true  - separate color planes: RRR..., GGG..., BBB...
                        // Can be use with Photometric Interpretation 
                        //   RGB
                        //   YBR_FULL
                        //   CMYK(Retired)
                        //   HSV(Retired)
                        //   ARGB(Retired)
};

