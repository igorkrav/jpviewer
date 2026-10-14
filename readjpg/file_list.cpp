/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#include "file_list.h"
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
            //std::wstring ext = entry.path().extension().wstring();
            //if (
            //    iequalsW(ext, L".dcm") ||
            //    iequalsW(ext, L".img") ||
            //    iequalsW(ext, L".jxl") ||
            //    iequalsW(ext, L".jpg") ||
            //    iequalsW(ext, L".jpeg")
            //    )
            {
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
        }
        // std::wcout << entry.path().wstring().c_str() << std::endl;
    }

    std::sort(files.begin(), files.end());

    if (!name.empty()) {
        auto it = std::find(files.begin(), files.end(), name);

        // 2. Check if the element was actually found
        if (it != files.end()) {
            // 3. Subtract vec.begin() to get the 0-based index
            current_index = static_cast<int>( it - files.begin());
        }
    }
    else {
        current_index = 0;
    }

    return true;
}
