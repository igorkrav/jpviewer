#include "jxlImage.h"
#include <jxl/decode_cxx.h>
#include <jxl/resizable_parallel_runner_cxx.h>

//static bool jxlRegistered = Image::registerType(L".jxl", [](const wchar_t* filename) {
//    return std::make_unique<jxlImage>(filename);
//    });

const wchar_t jxlImage::imageType[] = L".jxl";

jxlImage::jxlImage(const wchar_t* filename)
    : Image(filename)
{
}

int jxlImage::decode()
{

    return decode_jxl();
}

int jxlImage::decode_jxl()
{

    // 1. Create the decoder instance
    auto dec = JxlDecoderMake(nullptr);
    if (!dec) {
        //std::cerr << "JxlDecoderMake failed" << std::endl;
        return 0;
    }

    // 2. Subscribe to the events we care about (Basic Info & Pixel Full Frames)
    if (JXL_DEC_SUCCESS != JxlDecoderSubscribeEvents(dec.get(), JXL_DEC_BASIC_INFO | JXL_DEC_FULL_IMAGE)) {
        //std::cerr << "JxlDecoderSubscribeEvents failed" << std::endl;
        return 0;
    }

    // 3. (Optional) Set up multi-threading for faster decoding
    auto runner = JxlResizableParallelRunnerMake(nullptr);
    if (JXL_DEC_SUCCESS != JxlDecoderSetParallelRunner(dec.get(), JxlResizableParallelRunner, runner.get())) {
        //std::cerr << "JxlDecoderSetParallelRunner failed" << std::endl;
        return 0;
    }

    // Set the input data buffer
    JxlDecoderSetInput(dec.get(), compressedBuf, compressedSize);
    JxlDecoderCloseInput(dec.get());

    // 4. Configure output format (RGBA 8-bit per channel)
    JxlPixelFormat format = {};
    format.num_channels = 4;
    format.data_type = JXL_TYPE_UINT8;
    format.endianness = JXL_NATIVE_ENDIAN;
    format.align = 0;

    JxlBasicInfo info{ 0 };

    // 5. Run the decoding state machine loop
    while (true) {
        const JxlDecoderStatus status = JxlDecoderProcessInput(dec.get());

        if (status == JXL_DEC_ERROR) {
            // std::cerr << "Decoder error occurred" << std::endl;
            return 0;
        }
        else if (status == JXL_DEC_NEED_MORE_INPUT) {
            // std::cerr << "Error: Unexpected end of input file" << std::endl;
            return 0;
        }
        else if (status == JXL_DEC_BASIC_INFO) {
            // Retrieve image dimensions
            if (JXL_DEC_SUCCESS != JxlDecoderGetBasicInfo(dec.get(), &info)) {
                //std::cerr << "JxlDecoderGetBasicInfo failed" << std::endl;
                return 0;
            }
            //std::cout << "Image dimensions: " << info.xsize << "x" << info.ysize << std::endl;

            // Adjust parallel runner threads based on image constraints
            JxlResizableParallelRunnerSetThreads(runner.get(), JxlResizableParallelRunnerSuggestThreads(info.xsize, info.ysize));
        }
        else if (status == JXL_DEC_NEED_IMAGE_OUT_BUFFER) {
            // Calculate buffer size needed for raw pixels and allocate it
            size_t buffer_size;
            if (JXL_DEC_SUCCESS != JxlDecoderImageOutBufferSize(dec.get(), &format, &buffer_size)) {
                //std::cerr << "JxlDecoderImageOutBufferSize failed" << std::endl;
                return 0;
            }

            imgsize = (int) buffer_size;
            imgBuf = (unsigned char*)malloc(buffer_size);

            // Hand the memory block over to the decoder
            if (JXL_DEC_SUCCESS != JxlDecoderSetImageOutBuffer(
                dec.get(), &format, imgBuf, buffer_size)) {
                //std::cerr << "JxlDecoderSetImageOutBuffer failed" << std::endl;
                return 0;
            }
        }
        else if (status == JXL_DEC_FULL_IMAGE) {
            // This frame is fully decoded!
            //std::cout << "Successfully decoded frame to memory buffer (" << pixels.size() << " bytes)." << std::endl;
        }
        else if (status == JXL_DEC_SUCCESS) {
            // Entire decoding process is finished
            break;
        }
    }

    // At this stage, 'pixels' contains the uncompressed RGBA pixel payload
    width = info.xsize;
    height = info.ysize;
    orientation = info.orientation;
    channels = format.num_channels;
    subsamp = 0; // Not applicable for JXL, but set to 0 for consistency

    return 1;
}
