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
    }
}

int Image::open()
{
    // load the image file into compressedBuf and set compressedSize
    int result = 1;// load_file();
    result = load_file();

    if (compressedSize <= 0 || compressedBuf == nullptr) {
        free(compressedBuf);
        return 0;
    }

    result = decode();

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

std::unique_ptr<Image> Image::create(const std::wstring& type, const wchar_t* filename) {
    auto& registry = getRegistry();
    auto it = registry.find(to_lowercase(type));
    if (it != registry.end()) {
        return it->second(filename); // Execute the stored creator function
    }
    //throw std::invalid_argument(L"Unknown Image type: " + type);
    return nullptr;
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