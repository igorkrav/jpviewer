// LibraryInit.cpp
#include "LibraryInit.h"
#include "jxlImage.h"
#include "DicomImage.h"
#include "jpegImage.h"
#include "Parser.h"

void InitializeImageLib() {
    // This empty function forces the linker to look at this file,
    // and by referencing the types here, it pulls in their compilation units.
    static bool initialized = false;
    if (!initialized) {
        // Explicitly force registration if automatic registration gets stripped
        Image::registerType(L".jxl", [](const wchar_t* filename) {
            return std::make_unique<jxlImage>(filename);
            });
        Image::registerType(L".dcm", [](const wchar_t* filename) {
            return std::make_unique<DicomImage>(filename);
            });
        Image::registerType(L".img", [](const wchar_t* filename) {
            return std::make_unique<DicomImage>(filename);
            });
        Image::registerType(L".jpeg", [](const wchar_t* filename) {
            return std::make_unique<jpegImage>(filename, true);
            });
        Image::registerType(L".jpg", [](const wchar_t* filename) {
            return std::make_unique<jpegImage>(filename, true);
            });
        initialized = true;
    }
}