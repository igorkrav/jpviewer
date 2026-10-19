#include "Storage.h"
#include "file_list.h"
#include <queue>
#include <mutex>
#include <iostream>

bool Storage::Load()
{
    if (!files->load_files(path.c_str()))
        return false;
    
    if (files->is_zip() || files->is_file()) {
        if (!files->get_current_image()) {
            Load(0);
            files->set_current_index(0);
        }
    }

    Load(1);
    Load(-1);

    return true;
}

bool Storage::Load(int step)
{
// DEBUG
//std::cout << "  2: preloading next\n";

    int idx = -1;
    if (step > 0)
        idx = files->find_next(true);
    else if (step < 0)
        idx = files->find_prev(true);
    else
        idx = files->get_current_index();

    if (!files || idx < 0 || idx >= files->get_total_files()) {
// DEBUG
//std::cout << "  2: next not found\n";
        return false;
    }

    auto image = createImage(idx);

    if (image) {
        if (!image->is_loaded() && !image->is_texture())
            OpenImage(image);
    }

    CheckLoadedCount();

    return false;
}

// Check if cache is overloaded - exeeds the number of max cache size
// delete extra images
void Storage::CheckLoadedCount()
{
}

// return false to enforce close processing
bool Storage::Process(StorageWorkItem& item)
{
    switch (item.getCommand()) {
    case StorageWorkItem::quit:
        return false;
    case StorageWorkItem::open:
        Open(item.getText().c_str());
        break;
    case StorageWorkItem::update:
        Load(item.getStep());
        break;
    }
    return true;
}

bool Storage::OpenImage(std::shared_ptr<Image>& image)
{
    return files->open_image(image);
}

Storage::Storage(const std::wstring& path)
    : path(path)
{
    files = std::make_unique<file_list>();
}

void Storage::Open(const wchar_t* name)
{
    path = name;
    Load();
    //files->load_from_directory(name);
}

bool Storage::isDirRead() const
{
    return files->is_dir_read();
}

std::shared_ptr<Image> Storage::createImage(int idx)
{
    if (!files) 
        return std::shared_ptr<Image>();

    return files->create_image(idx);
}

std::shared_ptr<Image> Storage::getImage()
{
    return files ? files->get_current_image() : nullptr;
}

void Storage::setCurrentImage(std::shared_ptr<Image>& image)
{
    files->set_current_image(image);
}

int Storage::getImageCount() const
{
    return files ? files->get_total_files() : 0;
}

int Storage::getCurrentImageIndex() const
{
    return files ? files->get_current_index() : -1;
}

bool Storage::next(bool enforce)
{
    if (!files) return false;

    return files->next(enforce);
}

bool Storage::prev(bool enforce) {
    if (!files) return false;

    return files->prev(enforce);
}

const std::wstring Storage::getFileName(int idx) const
{
    return files ? files->get_file_name(idx) : std::wstring();
}
