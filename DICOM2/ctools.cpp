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

void Split( std::string& str, char delimiter, std::vector<std::string>& Tokens)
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
