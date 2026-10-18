#pragma once
#include <vector>
#include <string>
#include <memory>

namespace miniz_cpp {
    class zip_file;
}

class ZipDir
{
public:
    ZipDir() = default;
    ZipDir(const std::wstring& zipname)
        : zipname(zipname)
        , zip(nullptr)
    {
    }
    ~ZipDir() noexcept;

    bool open();

    bool list(std::vector<std::wstring>& list);
    bool list(std::wstring& fname, std::vector<std::wstring>& list);
    std::vector<char> read(const wchar_t* fname);
    std::vector<char> read(const wchar_t* zname, const wchar_t* fname);

    static bool readZip(std::wstring& fname, std::vector<std::wstring>& list);
    static std::vector<char> readFile(const wchar_t* zname, const wchar_t* fname);

    static bool list(miniz_cpp::zip_file*, std::vector<std::wstring>& list);
    static std::vector<char> read(miniz_cpp::zip_file*, const wchar_t* fname);

protected:
    miniz_cpp::zip_file* zip;
    std::wstring zipname;
public:

};

