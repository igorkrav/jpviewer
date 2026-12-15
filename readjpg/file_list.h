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

class ZipDir;

class file_item
{
public:
    file_item() = default;

    file_item(const std::wstring& filename, int id, const std::wstring ext = L"")
        : filename(filename), id(id), type(ext)
    {
    }

    // create image if it wasn't created
    // return shared_ptr to Image
    std::shared_ptr<Image> create_image();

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

    void set_image(std::shared_ptr<Image>& img) {
        jpeg = img;
        type = img->getType();
    }

    bool is_image() const {
        if (!jpeg) return false;
        //if (nullptr == jpeg) return false;
        return          true;
    }
    std::shared_ptr<Image> getImage() { return jpeg; }
    const wchar_t* getName() const { return filename.c_str(); }
    const int getId() const { return id; }
    const wchar_t* getType()
    {
        if (type == L"none")
            return nullptr;
        if (!type.empty()) {
            return type.c_str();
        }

        if (jpeg) {
            type = jpeg->getType();
            if (!type.empty()) {
                return type.c_str();
            }
        }

        type = Image::getFileType(filename.c_str());
        if (type.empty()) {
            type = L"none";
            return nullptr;
        }

        return type.c_str();
    }

protected:
    std::wstring filename;
    std::wstring type;
    int          id = -1;
    std::shared_ptr<Image> jpeg;    // current image
};

typedef std::vector<file_item> StringList;

class file_list
{
public:
    file_list();
    virtual ~file_list();

    bool load_files(const wchar_t* directory);
    bool open_image(std::shared_ptr<Image>& image);

    bool is_zip() const { return isZip; }
    bool is_file() const { return isFile; }
    bool is_dir_read() const { return dir_read; }

    bool is_last() const { return current_index >= files.size() - 1; }
    bool is_first() const { return current_index <= 0; }

    std::shared_ptr<Image> create_image(int idx);

    const wchar_t* get_file(int idx) const {
        if (idx < 0 || idx >= files.size()) return nullptr;
        return files[idx].getName();
    }
    const wchar_t* get_current() const {
        return get_file(current_index);
    }
    void set_current_image(std::shared_ptr<Image>& img) {
        current_image = img;
        current_index = 99;
        //return get_image(get_current_index());
    }

    std::shared_ptr<Image> get_current_image() {
        return current_image;
        //return get_image(get_current_index());
    }
    std::shared_ptr<Image> get_image(int idx) {
        static const std::shared_ptr<Image> empty_ptr;
        if (idx < 0 || idx >= files.size()) return empty_ptr;
        return files[idx].getImage();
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
            current_image = files[v].getImage();
        }
    }

    int get_next(bool force) {
        if (files.empty()) return 0;
        if (current_index < files.size() - 1)
        {
            return current_index + 1;
        }
        if (force) {
            return 0;
        }
        return current_index;
    }

    bool next(bool force) {
        if (files.empty()) return false;
        int idx = get_next(force);
        if (current_index != idx)
        {
            current_index = idx;
            current_image = files[idx].getImage();
            return true;
        }
        return false;
    }

    bool prev(bool force) {
        if (files.empty()) return false;
        int idx = get_prev(force);
        if (current_index != idx)
        {
            current_index = idx;
            current_image = files[idx].getImage();
            return true;
        }
        return false;
    }

    int get_prev(bool force) {
        if (files.empty()) return 0;
        if (current_index > 0) {
            return current_index - 1;
        }
        if (force && files.size() > 1) {
            return (int) files.size() - 1;
        }
        return current_index;
    }

    int find_next(bool force) {
        //if (current_index < 0 ||
        //    current_index >= files->)
        //{

        //}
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
            if (files.at(idx).is_image()) {
                return idx;
            }
            auto type = files.at(idx).getType();
            if (type) {
                //current_index = idx;
                return idx;
            }
            files.erase(files.begin() + idx);
            if (idx < current_index) {
                if (current_index > 0)
                    current_index--;
            }
        } while (1);
        return -1;
    }
    int find_prev(bool force) {
        if (files.size() < 1)
            return -1;

        if (current_index < 0)
            current_index = 0;
        if (current_index >= files.size())
            current_index = static_cast<int>( files.size()) - 1;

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
            if (files.at(idx).is_image()) {
                return idx;
            }
            auto type = files.at(idx).getType();
            if (type) {
                //current_index = idx;
                return idx;
            }

            files.erase(files.begin() + idx);

            // for testing
            if (idx < current_index) {
                if (current_index > 0)
                    current_index--;
            }
            idx--;
        } while (1);
        return -1;
    }

protected:
    bool load_from_directory(const wchar_t* directory);
    bool load_from_zip(const wchar_t* directory);

protected:
    std::wstring m_path;
    StringList files;
    std::shared_ptr<Image> current_image;
    std::unique_ptr<ZipDir> zipOpener;
    int current_index = 0;
    bool isZip;
    bool isFile;
    bool dir_read; // is folder content (either zip or folder) reading done
};
