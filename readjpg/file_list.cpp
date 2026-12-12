/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#include "file_list.h"
#include <memory>
#include <string>
#include <iostream>
#include <cstring>
#include <algorithm>
#include "ctools.h"
#include "ZipDir.h"

const std::wstring ZIP_EXT(L".zip");

#if __has_include(<filesystem>)
    #include <filesystem>
    namespace fs = std::filesystem;
#elif __has_include(<experimental/filesystem>)
    #include <experimental/filesystem>
    namespace fs = std::experimental::filesystem;
#else
    #error "Missing the <filesystem> header."
#endif

file_list::file_list()
    : current_index(0)
    , isZip(false)
    , dir_read(false)
    , isFile(true)
{
}

file_list::~file_list()
{
}

bool file_list::load_from_directory(const wchar_t* directory)
{
    // DEBUG
    std::wcout << "file_list::load_from_directory("
        << directory << ")\n";

    std::filesystem::path dirPath;
    std::wstring name;

    if (fs::is_directory(directory)) {
        dirPath = directory;
    }
    else
    {
        if (fs::is_regular_file(directory)) {

            isFile = true;
            std::filesystem::path filePath = directory;
            dirPath = filePath.parent_path();
            std::filesystem::path fname = filePath.filename();

            if (dirPath.empty()) {
                dirPath = L".";
            }
            std::filesystem::path _name = dirPath / fname;
            name = _name.wstring();
        }
        else {
            std::wcerr << L"Error: " << directory << L" path doesn't exist." << std::endl;
            return false;
            //dirPath = L".\\";
        }
    }

    files.clear();
    for (const auto& entry : fs::directory_iterator(dirPath)) {
        if (entry.is_regular_file()) {
            try {
                std::wstring name(entry.path().wstring());
                int id = (int)files.size();
                files.emplace_back(
                    name,
                    id
                );
            }
            catch (const std::exception& e) {
                // Handle the conversion failure
                (void)e;
            }
        }
        // std::wcout << entry.path().wstring().c_str() << std::endl;
    }

    if (files.empty()) {
        current_index = -1;
        return false;
    }

    std::sort(files.begin(), files.end());

    if (!name.empty()) {
        auto it = std::find(files.begin(), files.end(), name);

        // DEBUG
        std::wcout << "trying find"
            << name.c_str() << ")\n";

        // 2. Check if the element was actually found
        if (it != files.end()) {
            // 3. Subtract vec.begin() to get the 0-based index
            current_index = static_cast<int>( it - files.begin());
            if (current_image) {
                it->set_image(current_image);
            }
            else
            {
                it->create_image();
            }
            current_image = it->getImage();
        }
        else {
            current_index = 0;
            current_image = files.begin()->getImage();
        }
    }
    else {
        current_index = 0;
        current_image = files.begin()->getImage();
    }

    for (auto& f : files) {
        f.create_image();
    }

    return true;
}

bool file_list::load_from_zip(const wchar_t* directory)
{
    m_path = directory;

    if (!zipOpener) {
        zipOpener = std::make_unique<ZipDir>(directory);
    }
    std::wcout << "Opening zip: " << directory << std::endl;
    if (zipOpener) {
        std::vector<std::wstring> strings;
        zipOpener->list(strings);
        if (strings.size() > 0) {
            for (auto& s : strings) {
                // files filtered by ext already
                int id = (int)files.size();
                std::filesystem::path p = s;

                files.emplace_back(s,id,p.extension().wstring());
            }
        }
    }
    std::cout << files.size() << " images in zip"<< std::endl;

    return files.size()>0;
}

bool file_list::load_files(const wchar_t* directory)
{
    std::filesystem::path p = directory;
    std::wstring ext = p.extension().wstring();
    isZip = iequalsW(ext, ZIP_EXT);

    bool res = false;

    if (isZip)
    {
        res = load_from_zip(directory);
    }
    else {
        res = load_from_directory(directory);
    }

    dir_read = true;

    return res;
}

bool file_list::open_image(std::shared_ptr<Image>& image)
{
    if (isZip) {
        // read zip buffer
        
        auto data = zipOpener->read(image->get_filename().c_str());

        // open image from buffer
        if (data.size() > 0) {
            return image->open(data.data(), (int) data.size());
        }
        else {
            // empty image - set error here
            image->set_error(true);
            return false;
        }
    }
    return image->open();
}

std::shared_ptr<Image> file_list::create_image(int idx)
{
    if (idx < 0 || idx >= files.size())
        return std::shared_ptr<Image>();

    return files[idx].create_image();
}

std::shared_ptr<Image> file_item::create_image()
{
    if (is_image()) return jpeg;

    jpeg = Image::create(getName(), type.c_str());

    return jpeg;
}
