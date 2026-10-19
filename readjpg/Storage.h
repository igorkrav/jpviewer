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
    Storage() = default;
    Storage(const std::wstring& path);
    bool Process(StorageWorkItem& item);
    bool OpenImage(std::shared_ptr<Image>& image);

    bool isDirRead() const;

    const wchar_t* getStartPath() const { return path.c_str(); }
    std::shared_ptr<Image> createImage(int idx);
    std::shared_ptr<Image> getImage();
    void setCurrentImage(std::shared_ptr<Image>& image);
    int getImageCount() const;
    int getCurrentImageIndex() const;
    bool next(bool enforce);
    bool prev(bool enforce);

    // properties
    const std::wstring getFileName(int idx) const;
protected:
    bool Load();
    void Open(const wchar_t* name);
    //bool Update(int step, bool enforce);
    bool Load(int step);
    void CheckLoadedCount();

protected:
    std::wstring path;
    bool isZip;

    std::unique_ptr<file_list> files;
    //std::shared_ptr<Image> jpeg;    // current image
};

