#pragma once
#include <memory>
#include <map>
#include <string>

class file_list;
class Image;

class StorageWorkItem
{
public:
    enum Commands {
        open,
        update,
        quit,
        last
    };
    StorageWorkItem() = default;
    StorageWorkItem(Commands command, bool flag, const wchar_t* text, int step)
        : command(command), flag(flag), text(text), step(step)
    {
    }
    Commands getCommand() const noexcept {return command;}
    bool     getFlag()    const noexcept {return flag;}
    int      getStep()    const noexcept {return step;}
    const std::wstring getText()  const noexcept {
        return text;
    }
protected:
    Commands     command = last;
    bool         flag = false;
    int          step = 0;
    std::wstring text;
};

class Storage
{
public:
    enum State {
        loading,
        loaded,
        noimage
    };

    Storage() = default;
    Storage(const std::wstring& path);
    bool Process(StorageWorkItem& item);

    std::unique_ptr<Image>& getImage() { return jpeg; }
    int getImageCount() const;
    int getCurrentImageIndex() const;
    State getState() const { return state; }

protected:
    bool Load();
    void Open(const wchar_t* name);
    bool Update(int step, bool enforce);
    bool Preload(int step);

protected:
    std::wstring path;

    std::unique_ptr<file_list> files;
    //std::map<int, std::unique_ptr<Image>> jpegCache;
    std::shared_ptr<Image> jpeg;    // current image
    State state = loading;

public:
};

