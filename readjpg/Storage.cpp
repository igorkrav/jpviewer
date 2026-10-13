#include "Storage.h"
#include "file_list.h"
#include <queue>
#include <mutex>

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

    int idx = files->get_current_index();
    int cur_id = files->get_current_id();
    //int idx_next = idx + step;
    //if (idx_next < 0 || idx_next >= files->get_total_files()) return;

    bool updated = false;
    // Update current index
    if (step > 0) {
        updated = files->next(force);
    }
    else if (step < 0) {
        updated = files->prev(force);
    }
    else
        updated = true;

    int id_next = files->get_current_id();

    if (!updated) return false;
    // Check if the current image is already in the cache
    {
        if (jpeg)
            jpegCache.try_emplace(cur_id, std::move(jpeg));

        auto it = jpegCache.find(id_next);
        if (it != jpegCache.end()) {
            it->second->set_isNew(true);
            jpeg = std::move(it->second);
            jpegCache.erase(it);
        }
        else {
            std::unique_ptr<Image> tmp = Image::create(files->get_current());
            if (tmp != nullptr) {
                tmp->open();
                jpeg = std::move(tmp);
            }
        }
    }

    //if (jpeg && (jpeg->is_loaded() || jpeg->is_texture())) {
    //    //
    //}

    // Manage cache size
    {
        if (jpegCache.size() > 5) {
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
    }

    // Preload the next image
//    int id = files->get_id(files->get_current_index());
//    if (id >= 0)
//        scheduleJpeg(id + step);

    return true;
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
    case StorageWorkItem::next:
        Update(1, item.getFlag());
        break;
    case StorageWorkItem::prev:
        Update(-1, item.getFlag());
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
