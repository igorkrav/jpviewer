#include <filesystem>
#include <iostream>
#include <fstream>
#include <stdexcept>

#include "Image.h"
#include "ctools.h"

Image::Image(const wchar_t* filename, bool delay_load)
    : filename(filename)
    , imgBuf(nullptr), width(0), height(0), subsamp(0)
    , compressedBuf(nullptr), compressedSize(0)
    , tx(nullptr)
    , channels(0)
{
    // std::cout << "Loading image: " << std::filesystem::path(filename).string() << " (" << width << "x" << height << ")" << std::endl;
    //if (!delay_load) {
    //    load();
    //}
}

int Image::load_file()
{
    std::filesystem::path filePath(filename);
    std::ifstream file(filePath, std::ios::binary | std::ios::ate);

    if (!file.is_open()) {
        return 0;
    }

    // Get the current position (which is the end of the file, yielding the size)
    compressedSize = static_cast<int> (file.tellg());

    // Seek back to the beginning to start reading
    file.seekg(0, std::ios::beg);

    // Allocate a vector buffer of the exact required size
    compressedBuf = (unsigned char*)malloc(compressedSize);

    // Read the contents as a continuous block of raw bytes
    if (!file.read(reinterpret_cast<char*>(compressedBuf), compressedSize)) {
        free(compressedBuf);
        compressedBuf = nullptr;
        compressedSize = 0;

        return 0;
    }

    return 1;
}

unsigned char* Image::load_file(const wchar_t* filename, int& size)
{
    std::filesystem::path filePath(filename);
    std::ifstream file(filePath, std::ios::binary | std::ios::ate);

    if (!file.is_open()) {
        return nullptr;
    }

    // Get the current position (which is the end of the file, yielding the size)
    int fsize = static_cast<int> (file.tellg());
    if (size <= 0) {        // if size wasn't requested - read entire file
        size = fsize;
    }
    else {                  // file is smaller than asked 
        if (size >= fsize) {
            return nullptr;
        }
    }

    // Seek back to the beginning to start reading
    file.seekg(0, std::ios::beg);

    // Allocate a vector buffer of the exact required size
    unsigned char* buf = new unsigned char[size];

    // Read the contents as a continuous block of raw bytes
    if (!file.read(static_cast<char*>(static_cast<void*>(buf)), size)) {
        delete[] buf;
        return nullptr;
    }

    return buf;
}

void Image::load_texture()
{
    if (tx == nullptr) {
        tx = std::make_unique<Texture>(
            get_width(),
            get_height(),
            get_channels(),
            get_buffer()
            , precision);

        free_buffer();
    }
}
const std::wstring Image::get_filename_only() const
{
    std::filesystem::path filePath = filename;
    return filePath.filename().wstring();
}

void Image::free_buffer()
{
    if (imgBuf) {
        free(imgBuf);
        imgBuf = nullptr;
        imgsize = 0;
    }
}

int Image::open()
{
    // load the image file into compressedBuf and set compressedSize
    int result = 1;// load_file();
    result = load_file();

    if (compressedSize <= 0 || compressedBuf == nullptr) {
        free(compressedBuf);
        compressedBuf = nullptr;
        compressedSize = 0;
        return 0;
    }

    orientation = readOrientation();

    result = decode();

    free(compressedBuf);
    compressedBuf = nullptr;
    compressedSize = 0;

    if (1 == result) {
        is_decoded = true;
    }
    else
    {
        isError = true;
    }

    return result;
}

int Image::open(const char* buf, int bufSize)
{
    int result = 1;// load_file();
    compressedSize = bufSize;
    compressedBuf = (unsigned char*) buf;

    orientation = readOrientation();

    result = decode();

    compressedBuf = nullptr;
    compressedSize = 0;

    if (1 == result) {
        is_decoded = true;
    }
    else
    {
        isError = true;
    }

    return result;
}

// Meyers Singleton ensures the map is safely initialized before any registration happens
std::unordered_map<std::wstring, Image::CreatorFunc>& Image::getRegistry() {
    static std::unordered_map<std::wstring, CreatorFunc> registry;
    return registry;
}

bool Image::registerType(const std::wstring& type, CreatorFunc creator) {
    getRegistry()[type] = creator;
    return true;
}

std::shared_ptr<Image> Image::create(const wchar_t* filename, const wchar_t * _type) {
    std::wstring type(L"");
    if (_type)
        type = _type;

    if (type.empty())
        type = getFileType(filename);

    auto& registry = getRegistry();
    auto it = registry.find(to_lowercase(type));
    if (it != registry.end()) {
        return it->second(filename); // Execute the stored creator function
    }
    //throw std::invalid_argument(L"Unknown Image type: " + type);
    return nullptr;
}

std::wstring Image::getFileType(const wchar_t* filename)
{
    // read first 132 bytes
    int sz = 132;
    unsigned char* buf = load_file(filename, sz);
    if (!buf)
        return std::wstring();

    std::wstring res(L"");

    const int b0 = buf[0] & 255, b1 = buf[1] & 255, b2 = buf[2] & 255, b3 = buf[3] & 255;

    const int bj1 = (b0 << 24) + (b1 << 16) + (b2 << 8) + b3;
    const int bj2 = (buf[4] & 0xff << 24) + (buf[5] & 0xff << 16) + (buf[6] & 0xff << 8) + buf[7] & 0xff;


    // JPEG
    if (b0 == 255 && b1 == 216 && b2 == 255)
        res = L".jpeg";
    else
    if (b0 == 255 && b1 == 10)
        res = L".jxl";
    else
    // DICOM ("DICM" at offset 128)
    if (buf[128] == 68 && buf[129] == 73 && buf[130] == 67 && buf[131] == 77)
        res = L".dcm";
    else
    // ACR/NEMA with first tag = (00008,00xx)
    if (b0 == 8 && b1 == 0 && b3 == 0)
        res = L".dcm";
    else
        // jxl - 00 00 00 0C 4A 58 4C 20 0D 0A 87 0A
    if (
        buf[0] == 0 && buf[1] == 0 && buf[2] == 0 && buf[3] == 0xc &&
        buf[4] == 0x4a && buf[5] == 0x58 && buf[6] == 0x4c && buf[7] == 0x20 &&
        buf[8] == 0xd && buf[9] == 0xa && buf[10] == 0x87 && buf[11] == 0xa
        )
        res = L".jxl";

    delete[] buf;
    return res;
}

std::wstring Image::getFileType()
{
    if (fileType.empty())
        fileType = getFileType(filename.c_str());
    return fileType;
}

void Image::find_min_max()
{
    int max = 0;
    int min = 0xffff;
    int imax = 0, imin = 0;
    if (precision > 8) {
        unsigned short* b = reinterpret_cast<unsigned short*>(imgBuf);
        for (int i = 0; i < imgsize / 2; ++i) {
            if (b[i] == 0xcdcd) {
                int b = 0;
            }
            if (max < b[i]) {
                (max = b[i]);
                imax = i;
            }
            if (min > b[i]) {
                (min = b[i]);
                imin = i;
            }
        }
        int a = 0;
    }
}