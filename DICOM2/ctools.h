#pragma once

#include <vector>
#include <algorithm>
#include <cctype>
#include <locale>

template<typename... Args>
std::string stdprintf(const char* format, Args... args)
{
    static const int initial_buf_size = 1024;
    std::string buf1(initial_buf_size, '\0');

    // Use snprintf with variadic pack expansion
    int len = snprintf(&buf1[0], initial_buf_size, format, args...) + 1;

    if (len < initial_buf_size)
    {
        buf1.resize(len - 1);
        return buf1;
    }

    std::string buf2(len, '\0');
    snprintf(&buf2[0], len, format, args...);
    buf2.resize(len - 1);
    return buf2;
}

void Tokenize_w( wchar_t* str, const wchar_t* splitstr, std::vector<std::wstring>& Tokens);
void Tokenize( char* str, const char* splitstr, std::vector<std::string>& Tokens);
void Tokenize( const std::string& str, const char* splitstr, std::vector<std::string>& Tokens);

void Split( const char* str, char delimiter, std::vector<std::string>& Tokens);
void Split( const std::string& str, char delimiter, std::vector<std::string>& Tokens);
void Split( const std::string& str, const std::string& delimiter, std::vector<std::string>& Tokens);

bool iequalsW(const std::wstring& str1, const std::wstring& str2);
bool iequalsW(const std::wstring& str1, const wchar_t* str2);
bool iequalsW(const wchar_t* str1, const wchar_t* str2);

bool iequals(const std::string& str1, const std::string& str2);
bool iequals(const std::string& str1, const char* str2);
bool iequals(const char* str1, const char* str2);

std::wstring to_lowercase(const std::wstring& str);
std::string to_lowercase(const std::string& str);
 
std::string wstring_to_string(const std::wstring& wstr);
std::string wstring_to_string(const wchar_t* wstr);
std::wstring string_to_wstring(const std::string& str, const std::locale& loc = std::locale());

std::string CopyTrim(std::string& s);
std::string trim(const char* s);
std::string trim(std::string& s);
void Tolower(std::string& data);
double atof(const std::string& data);
void replaceAll(std::string& str, const std::string& from, const std::string& to);