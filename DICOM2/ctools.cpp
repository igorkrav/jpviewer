#include "Common.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string>
#include <string.h>
#include <vector>
#include "ctools.h"

#if defined(_MSC_VER)
    // Use Microsoft's strtok_s if available, or map as needed
#elif defined(__GNUC__)
    #define strtok_s(str, delim, context) strtok_r(str, delim, context)
#endif

void Tokenize( char* str, const char* splitstr, std::vector<std::string>& Tokens)
{
    char* Pos = 0;
    char* Token = strtok_s( str, splitstr, &Pos ); // Get first token

    while( Token )
    {
        Tokens.push_back( Token );

// Get next token, note that first parameter is nullptr
        Token = strtok_s( 0, splitstr, &Pos );
    }
}

void Tokenize( const std::string& str, const char* splitstr, std::vector<std::string>& Tokens)
{
    if (str.empty())
        return;

    char* strbuf = new char[str.length()+1];
    strcpy(strbuf, str.c_str());

    Tokenize( strbuf, splitstr, Tokens);

    delete [] strbuf;
}

void Tokenize_w( wchar_t* str, const wchar_t* splitstr, std::vector<std::wstring>& Tokens)
{
    wchar_t* Pos = 0;
    wchar_t* Token = std::wcstok( str, splitstr, &Pos ); // Get first token

    while( Token )
    {
        Tokens.push_back( Token );

// Get next token, note that first parameter is nullptr
        Token = std::wcstok( 0, splitstr, &Pos );
    }
}

void Split( const char* str, char delimiter, std::vector<std::string>& Tokens)
{
    std::string del(1,delimiter);
    std::string s(str);
    Split( s, del, Tokens);
}

void Split( const std::string& str, char delimiter, std::vector<std::string>& Tokens)
{
    std::string del(1,delimiter);
    Split( str, del, Tokens);
}

void Split( const std::string& str1, const std::string& delimiter, std::vector<std::string>& Tokens)
{
    std::size_t pos = 0;
    std::string token;
    std::string str = str1;

    while ((pos = str.find(delimiter)) != std::string::npos)
    {
        token = str.substr(0, pos);
        Tokens.push_back( token );
        str.erase(0, pos + delimiter.length());
    }
    if (str.length() > 0)
        Tokens.push_back( str );
}

bool iequalsW(const std::wstring& str1, const std::wstring& str2)
{
    if (str1.length() != str2.length()) {
        return false;
    }
    return std::equal(str1.begin(), str1.end(), str2.begin(),
        [](wchar_t c1, wchar_t c2) {
            return std::tolower(c1) == std::tolower(c2);
        });
}

bool iequalsW(const std::wstring& str1, const wchar_t* str2)
{
    return iequalsW(str1, std::wstring(str2));
}

bool iequalsW(const wchar_t* str1, const wchar_t* str2)
{
    return iequalsW(std::wstring(str1), std::wstring(str2));
}

bool iequals(const std::string& str1, const std::string& str2)
{
    if (str1.length() != str2.length()) {
        return false;
    }
    return std::equal(str1.begin(), str1.end(), str2.begin(),
        [](wchar_t c1, wchar_t c2) {
            return std::tolower(c1) == std::tolower(c2);
        });
}

bool iequals(const std::string& str1, const char* str2)
{
    return iequals(str1, std::string(str2));
}

bool iequals(const char* str1, const char* str2)
{
    return iequals(std::string(str1), std::string(str2));
}

std::wstring to_lowercase(const std::wstring& str) {
    std::wstring lowerStr = str;
    std::transform(lowerStr.begin(), lowerStr.end(), lowerStr.begin(), [](wchar_t c) {
        return std::tolower(c);
        });
    return lowerStr;
}
std::string to_lowercase(const std::string& str) {
    std::string lowerStr = str;
    std::transform(lowerStr.begin(), lowerStr.end(), lowerStr.begin(), [](unsigned char c) {
        return std::tolower(c);
        });
    return lowerStr;
}

std::string wstring_to_string2(const std::wstring& wstr)
{
    if (wstr.empty()) return {};

    // Determine required buffer size
    std::setlocale(LC_ALL, ""); // Set to environment default (e.g., en_US.UTF-8)
    size_t len = wstr.length() * MB_CUR_MAX + 1;
    std::string str(len, '\0');

    size_t res = std::wcstombs(&str[0], wstr.c_str(), len);
    if (res == static_cast<size_t>(-1)) {
        return ""; // Conversion error
    }

    str.resize(res);

    return str;
}

std::string wstring_to_string(const std::wstring& wstr)
{
    return wstring_to_string(wstr.c_str());
}

std::string wstring_to_string(const wchar_t* wstr)
{
    if (std::wcslen(wstr) < 1) return {};

    // Determine required buffer size
    std::setlocale(LC_ALL, ""); // Set to environment default (e.g., en_US.UTF-8)
    size_t len = std::wcslen(wstr) * MB_CUR_MAX + 1;
    std::string str(len, '\0');

    size_t res = std::wcstombs(&str[0], wstr, len);
    if (res == static_cast<size_t>(-1)) {
        return ""; // Conversion error
    }

    str.resize(res);

    return str;
}

std::wstring string_to_wstring(const std::string& str, const std::locale& loc)
{
    if (str.empty()) return std::wstring();

    // Get the ctype facet for the specified locale
    const auto& facet = std::use_facet<std::ctype<wchar_t>>(loc);

    std::wstring result(str.size(), L'\0');
    facet.widen(str.data(), str.data() + str.size(), result.data());

    return result;
}

std::string trim(const char* s)
{
    std::string data = s;

    return trim(data);
}

std::string CopyTrim(std::string& s)
{
    std::string data = s;

    return trim(data);
}

std::string trim(std::string& s)
{
    auto wsfront = std::find_if_not(s.begin(), s.end(), [](unsigned char c) {return std::isspace(c); });
    auto wsback = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c) {return std::isspace(c); }).base();
    return (wsback <= wsfront ? std::string() : std::string(wsfront, wsback));
}

void Tolower(std::string& data)
{
    std::transform(data.begin(), data.end(), data.begin(), ::tolower);
}

double atof(const std::string& data)
{
    std::string _data = trim(data.c_str());

    return atof(_data.c_str());
}

void replaceAll(std::string& str, const std::string& from, const std::string& to) {
    if (from.empty()) return; // Prevent infinite loop if 'from' is empty

    size_t start_pos = 0;
    // Keep searching for the substring starting from 'start_pos'
    while ((start_pos = str.find(from, start_pos)) != std::string::npos) {
        str.replace(start_pos, from.length(), to);

        // Move the pointer past the newly inserted text
        // This handles cases where 'to' contains 'from' (e.g., replacing "a" with "ab")
        start_pos += to.length();
    }
}