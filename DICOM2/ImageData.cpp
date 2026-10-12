#include "Common.h"
#include <string>
#include <cstring>
#include <cassert>

#include "Parser.h"
#include "ImageFile.h"
#include "ImageData.h"
#include "DICTION.H"
#include "Tree.h"
#include "DcmDict.h"
#include "ctools.h"

#include "jpegImage.h"

ImageData::ImageData(DicomTree* tree, int imageCount)
    : tree(tree)
    , imageCount(imageCount)
    , comprType(CompressionType::None)
    , planar_confg(0)
    , pixel_repr(0)
    , samples_per_pixel(1)
    , bits_allocated(8)
    , bits_stored(8)
    , high_bit(7)
    , isBE(false)
    , width (0)
    , height(0)
    , wwidth(256)
    , wcenter(127)
    , padding_value(0)
    , value_smallest(0)
    , value_largest(255)
    , isInverted(false)
    , isUsePalette(false)
    , transf_sntx("")
    , photom_intr("")
    , isPlanes(false)
    , isSigned(false)
{
    if (imageCount > 0) {
        frames.resize(imageCount);
    }
    else
    {
        frames.resize(1);
        this->imageCount = 1;
    }
}

std::shared_ptr<ImageFrame> ImageData::frame(int idx)
{
    if (idx >= 0 && idx < size()) {
            if (frames[idx] != nullptr) {
                return frames[idx];
            }
            DicomTree* image = tree;// ->FindTag(TAG_PIXEL_DATA);
            //if (!image) {
            //    return nullptr;
            //}

            if (idx >= 0 && size() > 1) {  // for multiframe image
                if (image->size() > 0 && idx < image->size()) {
                    // number of buffers in the sequence expected to be
                    // number of frames+2
                    // taking starting from second buffer
#ifdef _DEBUG
                    assert(image->size() == size() + 2);
#endif
                    image = static_cast<DicomTree*>( image->children()[idx+1]);
                }
            }
            else // single frame
            {
                switch (image->size()) {
                case 3:
                    // for singleframe DICOM the image buffer expected to be the second
                    image = static_cast<DicomTree*>(image->children()[1]);
                    break;
                case 0:
                    // just use image
                    //image = static_cast<DicomTree*>(image->children()[0]);
                    break;
                case 1:
                    // only one frame in the sequence - unexpected
#ifdef _DEBUG
                    assert(false);
#endif
                    image = static_cast<DicomTree*>(image->children()[0]);
                    break;
                default:
                    // other number of frames - completelly unexpected
#ifdef _DEBUG
                    //assert(false);
#endif
                    auto im = image->FindTag(DcmDict::D_SQ00);
                    if (im != nullptr) {
                        image = static_cast<DicomTree*>(image->children()[0]);
                    }
                    else
                    {
                        image = nullptr;
                    }
                    break;
                }
            }

            if (nullptr != image) {
                frames[idx] = CreateImage(image, idx);
                return frames[idx];
            }
            //    void* buffer = tree
            //    frames[idx]
    }
    return nullptr;
}

std::shared_ptr<ImageFrame> ImageData::CreateImage(DicomTree* image, int idx)
{
    // 
    comprType = getComprType();
    switch (comprType)
    {                       
    case Raw:
        return CreateRaw(image, idx);
        break;
    case JpegLossy:
        return CreateJpeg(image, idx);
        break;
    case JpegLosless:
        break;
    case JpegLsLossy:
        break;
    case JpegLsLosless:
        break;
    case Jpeg2000lossy:
        break;
    case Jpeg2000losless:
        break;
    case RLE:
        break;
    default:
        break;
    }

    return std::shared_ptr<ImageFrame>();
}

CompressionType ImageData::getComprType()
{
    std::string st(transf_sntx);

    if (transf_sntx.find("1.2.2") != std::string::npos)
        isBE = true;

    if (st.find("1.2.4.90") != std::string::npos)  //(*.jp2)
    {
        return CompressionType::Jpeg2000losless;
    }
    if (st.find("1.2.4.91") != std::string::npos)
    {
        return CompressionType::Jpeg2000lossy;
    }
    if (st.find("1.2.4.70") != std::string::npos ||
        st.find("1.2.4.57") != std::string::npos) //(*.jpg lossless)
    {
        return CompressionType::JpegLosless;
    }
    if (st.find("1.2.4.50") != std::string::npos ||
        st.find("1.2.4.51") != std::string::npos) //(*.jpg lossy 50 - 8/pbit; 51 - 12/pbit)
    {
        return CompressionType::JpegLossy;
    }
    if (st.find("1.2.5") != std::string::npos) //(RLE)
    {
        return CompressionType::RLE;
    }
    if (st.find("1.2.4.80") != std::string::npos) //JPG_LS
    {
        return CompressionType::JpegLsLossy;
    }
    if (st.find("1.2.4.81") != std::string::npos) //JPG_LS
    {
        return CompressionType::JpegLsLosless;
    }

    return CompressionType::Raw;
}

void ImageData::setPhotom_intr(const char* v)
{
    photom_intr = v;
    // check Photometric Interpretation here
    if (iequals(photom_intr, DcmDict::PHOTO_INTR_MONOCHROME1)) {
        isInverted = true;
        return;
    }
    if (iequals(photom_intr, DcmDict::PHOTO_INTR_PALETTE_COLOR)) {
        isUsePalette = true;
        return;
    }
}

void ImageData::setPlanar_confg(uint32_t v)
{
    planar_confg = v;
}

std::shared_ptr<ImageFrame> ImageData::CreateJpeg(DicomTree* image, int idx)
{
    if (image) {
        std::unique_ptr<jpegImage> jp = std::make_unique<jpegImage>();
        unsigned char* buf = jp->decompress_jpeg(
            image->data().tagbuffer(),
            image->data().length());
        if (buf != nullptr) {
            // will be processed in shader
            // ProcessPPV(buf, jp->get_buffer_size());

            std::unique_ptr<char[]> bufdest = std::make_unique<char[]>(jp->get_buffer_size());
            std::memcpy(bufdest.get(), buf, jp->get_buffer_size());

            if (buf) {
                // create ImageFrame here
                frames[idx] = std::make_shared<ImageFrame>(
                    std::move(bufdest),
                    jp->get_width(),
                    jp->get_height(),
                    jp->get_depth(),
                    idx
                );
                frames[idx]->setPrecision(jp->get_precision());
                frames[idx]->setComponents(jp->get_channels());
                return frames[idx];
            }
        }
    }
    return std::shared_ptr<ImageFrame>();
}

std::shared_ptr<ImageFrame> ImageData::CreateRaw(DicomTree* image, int idx)
{
    if (image) {
        if (image->data().isBuffer()) {
            // create ImageFrame here
            std::unique_ptr<char[]> buf = std::make_unique<char[]>(image->data().length());
            // will be processed in shader
            //ProcessPPV(image->data().tagbuffer(), image->data().length());
            std::memcpy(buf.get(), image->data().tagbuffer(), image->data().length());
            frames[idx] = std::make_shared<ImageFrame>(
                std::move(buf),
                getWidth(),
                getHeight(),
                getDepth(),
                idx
            );

            frames[idx]->setPrecision(getBits_allocated());
            frames[idx]->setComponents(getSamples_per_pixel());

            return frames[idx];
        }
    }
    return std::shared_ptr<ImageFrame>();
}

void ImageData::ProcessPPV(unsigned char* _buf, int len)
{
    if (padding_value != 0 && bits_stored > 8 && samples_per_pixel == 1) {
        unsigned short* buf = reinterpret_cast<unsigned short*> (_buf);

        for (size_t i = 0; i < len/2; ++i) {
            if (buf[i] == padding_value) {
                buf[i] = 0;
            }
        }
    }
}
