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
        next,
        prev,
        quit,
        last
    };
    StorageWorkItem() = default;
    StorageWorkItem(Commands command, bool flag, const wchar_t* text)
        : command(command), flag(flag), text(text)
    {
    }
    Commands getCommand() const noexcept {return command;}
    bool     getFlag()    const noexcept {return flag;}
    const std::wstring getText()  const noexcept {
        return text;
    }
protected:
    Commands     command = last;
    bool         flag = false;
    std::wstring text;
};

class Storage
{
public:
    Storage() = default;
    Storage(const std::wstring& path);
    bool Process(StorageWorkItem& item);

    std::unique_ptr<Image>& getImage() { return jpeg; }
    int getImageCount() const;
    int getCurrentImageIndex() const;

protected:
    bool Load();
    void Open(const wchar_t* name);
    bool Update(int step, bool enforce);

protected:
    std::wstring path;

    std::unique_ptr<file_list> files;
    std::map<int, std::unique_ptr<Image>> jpegCache;
    std::unique_ptr<Image> jpeg;    // current image

public:
};

