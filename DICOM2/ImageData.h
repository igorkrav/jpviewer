#pragma once
#include <vector>
#include <memory>
#include <string>

#include "ImageFrame.h"
class DicomTree;

class ImageData
{
public:
    ImageData(DicomTree* tree, int imageCount);

    int size() const noexcept { return imageCount; }
    std::shared_ptr <ImageFrame> frame(int = 0);
    std::shared_ptr <ImageFrame> CreateImage(DicomTree* image, int idx);
    CompressionType getComprType();

    void setTransf_sntx       (const char*  v) { transf_sntx = v; }
    void setPhotom_intr       (const char*  v) { photom_intr = v; }
    void setPlanar_confg      (uint32_t     v) noexcept { planar_confg = v; }
    void setPixel_repr        (uint32_t     v) noexcept { pixel_repr = v; }
    void setSamples_per_pixel (uint32_t     v) noexcept { samples_per_pixel = v; }
    void setBits_allocated    (uint32_t     v) noexcept { bits_allocated = v; }
    void setBits_stored       (uint32_t     v) noexcept { bits_stored = v; }
    void setHigh_bit          (uint32_t     v) noexcept { high_bit = v; }
    void setWidth             (uint32_t     v) noexcept { width = v; }
    void setHeight            (uint32_t     v) noexcept { height = v; }
    // windowing
    void setWWidth            (uint32_t     v) noexcept { wwidth = v; }
    void setWCenter           (uint32_t     v) noexcept { wcenter = v; }

    std::string& getTransf_sntx()             { return transf_sntx; }
    std::string& getPhotom_intr()             { return photom_intr; }
    uint32_t     getPlanar_confg()      const noexcept { return planar_confg; }
    uint32_t     getPixel_repr()        const noexcept { return pixel_repr; }
    uint32_t     getSamples_per_pixel() const noexcept { return samples_per_pixel; }
    uint32_t     getBits_allocated()    const noexcept { return bits_allocated; }
    uint32_t     getBits_stored()       const noexcept { return bits_stored; }
    uint32_t     getHigh_bit()          const noexcept { return high_bit; }
    uint32_t     getWidth()             const noexcept { return width; }
    uint32_t     getHeight()            const noexcept { return height; }
    // windowing
    uint32_t     getWWidth()             const noexcept { return wwidth; }
    uint32_t     getWCenter()            const noexcept { return wcenter; }
    // pixel size in bytes
    uint32_t     getDepth()            const noexcept  // bits per pixel
    {
        return (((bits_allocated-1)/8 + 1)* samples_per_pixel);
    }

protected:
    std::shared_ptr <ImageFrame> CreateJpeg(DicomTree* image, int idx);
    std::shared_ptr <ImageFrame> CreateRaw(DicomTree* image, int idx);

protected:
    std::vector<std::shared_ptr<ImageFrame>> frames;
    DicomTree* tree;
    int imageCount;

    // image params
    CompressionType comprType;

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
    bool     isBE;
};

