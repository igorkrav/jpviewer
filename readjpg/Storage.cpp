#include "Storage.h"
#include "file_list.h"
#include <queue>
#include <mutex>
#include <iostream>

bool Storage::Load()
{
    files = std::make_unique<file_list>();
    if (!files->load_from_directory(path.c_str()))
        return false;
    
    Update(0, true);

    return true;
}

bool Storage::Update(int step, bool force)
{
    if (!files) return false;
// DEBUG
//    std::cout << "  2: update: " << step << "\n";

    int idx = files->get_current_index();
    int cur_id = files->get_current_id();

    bool updated = false;
    // Update current index
    if (step > 0) {
        idx = files->next(force);
    }
    else if (step < 0) {
        idx = files->prev(force);
    }
    else
        updated = true;
// DEBUG
//std::cout << "  2: found next\n";

    updated = (idx >= 0);

    if (!updated) return false;

    state = loading;

    files->set_current_index(idx);
    int id_next = files->get_current_id();

    // Check if the current image is already in the cache
    if (jpeg) {
        jpegCache.try_emplace(cur_id, std::move(jpeg));
        if (jpeg)
            jpeg.reset();
// DEBUG
//std::cout << "  2: jpeg reset\n";
    }

    auto it = jpegCache.find(id_next);
    if (it != jpegCache.end()) {
        it->second->set_isNew(true);
        jpeg = std::move(it->second);
        jpegCache.erase(it);
        state = loaded;
// DEBUG
//std::cout << "  2: jpeg restored from cache\n";
    }
    else {
// DEBUG
//std::cout << "  2: jpeg creating new\n";
        std::unique_ptr<Image> tmp = Image::create(files->get_current());
        if (tmp != nullptr) {
            tmp->open();
            jpeg = std::move(tmp);
            state = loaded;
// DEBUG
//std::cout << "  2: jpeg assigned\n";
        }
        else {
            state = noimage;
        }
    }

    // Manage cache size
    if (jpegCache.size() > 5) {
// DEBUG
//std::cout << "  2: cleaning cache\n";

        std::queue<int> keysToRemove;
        for (const auto& [cacheIdx, jpegPtr] : jpegCache) {
            if (std::abs(files->get_current_index() - cacheIdx) > 2) {
                keysToRemove.push(cacheIdx);
            }
        }
        while (!keysToRemove.empty()) {
            jpegCache.erase(keysToRemove.front());
            keysToRemove.pop();
        }
    }

    // Preload the next image
    Preload(files->get_current_index() + step);

    return true;
}

bool Storage::Preload(int step)
{
// DEBUG
//std::cout << "  2: preloading next\n";

    int idx = -1;
    if (step > 0)
        idx = files->next(true);
    else
        idx = files->prev(true);

    if (!files || idx < 0 || idx >= files->get_total_files()) {
// DEBUG
//std::cout << "  2: next not found\n";
        return false;
    }

    int id = files->get_id(idx);

    auto it = jpegCache.find(id);

    if (it == jpegCache.end()) {
        auto img = Image::create(files->get_file(idx));
        if (img) {
            img->open();
            jpegCache.try_emplace(id, std::move(img));
// DEBUG
//std::cout << "  2: next added to cache\n";
            return true;
        }
    }
    else {
// DEBUG
//std::cout << "  2: next in cache already\n";
    }
    return false;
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
        Update(item.getStep(), item.getFlag());
        break;
    }
    return true;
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

    files->next(enforce);
}
bool Storage::prev(bool enforce) {

}
