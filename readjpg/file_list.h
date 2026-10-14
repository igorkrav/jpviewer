/*
 * Copyright(C) 2026 Igor Kravchenko <igorkrav@gmail.com>
 * 
 * Licensed under the MIT License. 
 * See the LICENSE file in the project root for full license information.
 */

#pragma once
#include <vector>
#include <string>
#include <filesystem>
#include "Image.h"

class file_item
{
public:
    file_item() = default;

    file_item(const std::wstring& filename, int id)
        : filename(filename), id(id)
    {
    }
    // Overloading the == operator
    bool operator==(const file_item& other) const {
        // Define what makes two students "equal"
        return (this->filename == other.filename && this->id == other.id);
    }
    bool operator==(const std::wstring & name) const {
        return (this->filename == name);
    }
    bool operator==(const int id) const {
        return (this->id == id);
    }
    bool operator<(const file_item& other) const {
        return this->filename < other.filename;
    }

    explicit operator std::wstring () const {
        return filename;
    }

    std::shared_ptr<Image>& getImage() { return jpeg; }
    const wchar_t* getName() const { return filename.c_str(); }
    const int getId() const { return id; }
    const wchar_t* getType()
    {
        if (type == L"none")
            return nullptr;
        if (type.empty()) {
            type = Image::getFileType(filename.c_str());
            if (type.empty()) {
                type = L"none";
                return nullptr;
            }
        }

        return type.c_str();
    }

protected:
    std::wstring filename;
    std::wstring type;
    int          id;
    std::shared_ptr<Image> jpeg;    // current image
};

typedef std::vector<file_item> StringList;

class file_list
{
public:
    file_list() : current_index(0) {}
    virtual ~file_list() {
        //if (files) {
        //    for (int i = 0; i < count; ++i) {
        //        delete[] files[i];
        //    }
        //    delete[] files;
        //}
    }
    bool load_from_directory(const wchar_t* directory);

    bool is_last() const { return current_index >= files.size() - 1; }
    bool is_first() const { return current_index <= 0; }

    const wchar_t* get_file(int idx) const {
        if (idx < 0 || idx >= files.size()) return nullptr;
        return files[idx].getName();
    }
    const wchar_t* get_current() const {
        return get_file(current_index);
    }
    const std::wstring get_file_name(int idx) const {
        if (idx < 0 || idx >= files.size()) return std::wstring();
        std::filesystem::path filePath = files[idx].getName();
        return filePath.filename().wstring();
    }
    int get_id(int idx) const {
        if (idx < 0 || idx >= files.size()) return -1;

        return files[idx].getId();
    }
    const std::wstring get_current_name() const {
        return get_file_name(current_index);
    }
    int get_current_id() const {
        return get_id(current_index);
    }
    int get_count() const { return static_cast<int>( files.size()); }
    const int get_current_in() const { return current_index; }
    const int get_current_index() const { return current_index; }
    const int get_total_files() const { return static_cast<int>(files.size()); }
    void  set_current_index(int v)
    {
        if (v >= 0 && v < files.size()) {
            current_index = v;
        }
    }

    int next(bool force) {
        int idx = current_index;
        if (idx < files.size() - 1)
        {
            idx++;
        }
        else {
            if (force && !files.empty()) {
                idx = 0; // wrap around to the first file
            }
            else
                return -1;
        }
        do {
            if (!files.size())
                return -1;
            if (idx >= files.size()) {
                if (force && !files.empty()) {
                    idx = 0; // wrap around to the first file
                }
                else
                    return -1;
            }
            auto type = files.at(idx).getType();
            if (type) {
                //current_index = idx;
                return idx;
            }
            files.erase(files.begin() + idx);
        } while (1);
        return -1;
    }
    int prev(bool force) {
        int idx = current_index;
        if (idx > 0)
        {
            idx--;
        }
        else {
            if (force && !files.empty()) {
                idx = static_cast<int>(files.size() - 1); // wrap around to the last file
            }
            else
                return -1;
        }
        do {
            if (!files.size())
                return -1;
            if (idx < 0) {
                if (force && !files.empty()) {
                    idx = static_cast<int>(files.size() - 1); // wrap around to the last file
                }
                else
                    return -1;
            }
            auto type = files.at(idx).getType();
            if (type) {
                //current_index = idx;
                return idx;
            }

            files.erase(files.begin() + idx);
            idx--;
        } while (1);
        return -1;
    }

protected:
    std::wstring m_path;
    StringList files;
    int current_index = 0;
};
