#include <algorithm>
#include <iostream>
#include <cstring>
#include <filesystem>

#pragma warning (push)
#pragma warning (disable: 4334)
#pragma warning (disable: 4127)
#include "miniz_cpp.hpp"
#pragma warning (pop)


#include "ZipDir.h"
#include <ctools.h>

ZipDir::~ZipDir() noexcept
{
    if (zip)
        delete zip;
}

bool ZipDir::open()
{
    try {
        zip = new miniz_cpp::zip_file(wstring_to_string(zipname));
        return true;
    }
    catch (const std::exception& e) {
        (void)e;
    }
    return false;
}

bool ZipDir::list(std::vector<std::wstring>& lst)
{
    if (!zip) {
        open();
    }
    if (!zip) {
        return false;
    }
    return list(zip, lst);
}

bool ZipDir::list(std::wstring& fname, std::vector<std::wstring>& lst)
{
    if (fname != zipname) {
        delete zip;
        zip = nullptr;
        zipname = fname;
    }

    if (!zip) {
        open();
    }
    if (!zip) {
        return false;
    }
    return list(zip, lst);
}

std::vector<char> ZipDir::read(const wchar_t* fname)
{
    if (!zip) {
        open();
    }
    if (!zip) {
        return std::vector<char>();
    }

    return read(zip, fname);
}

std::vector<char> ZipDir::read(const wchar_t* zname, const wchar_t* fname)
{
    if (zname != zipname) {
        delete zip;
        zip = nullptr;
        zipname = zname;
    }

    if (!zip) {
        open();
    }
    if (!zip) {
        return std::vector<char>();
    }

    return read(zip, fname);
}

bool ZipDir::readZip(std::wstring& fname, std::vector<std::wstring>& lst)
{
    try {
        miniz_cpp::zip_file file(wstring_to_string(fname));

        return list(&file, lst);
    }
    catch (const std::exception& e) {
        (void)e;
    }
    return false;
}

std::vector<char> ZipDir::readFile(const wchar_t* zipname, const wchar_t* fname)
{
    try {
        miniz_cpp::zip_file zip(wstring_to_string(zipname));

        return read(&zip, fname);
    }
    catch (const std::exception& e) {
        (void)e;
    }

    return std::vector<char>();
}

bool ZipDir::list(miniz_cpp::zip_file* zip, std::vector<std::wstring>& list)
{
#ifdef _DEBUG
    std::cout << "Reading info\n";
#endif
    auto members = zip->infolist();
#ifdef _DEBUG
    std::cout << members.size() << " files in zip\n";
    std::cout << "Checking for images\n";
#endif

    for (auto& member : members) {
        std::wstring ext = std::filesystem::path(member.filename).extension().wstring();
        if (!(
            iequalsW(ext, L".jxl") ||
            iequalsW(ext, L".jpg") ||
            iequalsW(ext, L".jpeg")||
            iequalsW(ext, L".dcm") ||
            iequalsW(ext, L".img")
            ))
            continue;

        list.push_back(string_to_wstring(member.filename));
    }
    return true;
}

std::vector<char> ZipDir::read(miniz_cpp::zip_file* zip, const wchar_t* fname)
{
    try {
        std::string content = zip->read(wstring_to_string(fname));

        // OR: Read directly into a vector of bytes
        std::vector<char> data(content.begin(), content.end());

        return data;
    }
    catch (const std::exception& e) {
        (void)e;
    }

    return std::vector<char>();
}
