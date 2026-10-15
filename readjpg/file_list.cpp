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

#if __has_include(<filesystem>)
    #include <filesystem>
    namespace fs = std::filesystem;
#elif __has_include(<experimental/filesystem>)
    #include <experimental/filesystem>
    namespace fs = std::experimental::filesystem;
#else
    #error "Missing the <filesystem> header."
#endif

bool file_list::load_from_directory(const wchar_t* directory)
{
    std::filesystem::path dirPath;
    std::wstring name;

    if (fs::is_directory(directory)) {
        dirPath = directory;
    }
    else
    {
        if (fs::is_regular_file(directory)) {

            std::filesystem::path filePath = directory;
            dirPath = filePath.parent_path();
            std::filesystem::path _dir = L".";
            std::filesystem::path _name = directory;
            _name = _dir / _name;
            name = _name.wstring();
            if (dirPath.empty()) {
                dirPath = L".";
            }
        }
        else {
            std::wcerr << L"Error: " << directory << L" path doesn't exist." << std::endl;
            return false;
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

std::shared_ptr<Image> file_list::create_image(int idx)
{
    if (idx < 0 || idx >= files.size())
        return std::shared_ptr<Image>();

    return files[idx].create_image();
}

std::shared_ptr<Image> file_item::create_image()
{
    if (is_image()) return jpeg;

    jpeg = Image::create(getName());

    return jpeg;
}
