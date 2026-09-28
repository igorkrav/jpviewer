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

//LPWSTR MByteToUnicode(LPCSTR multiByteStr, LPWSTR unicodeStr, DWORD size)
//{
//    if (!unicodeStr || !multiByteStr)
//        return nullptr;
//
//    // Get the required size of the buffer that receives the Unicode string. 
//    DWORD minSize;
//    minSize = MultiByteToWideChar (CP_ACP, 0, multiByteStr, -1, nullptr, 0);
//
//    if(size < minSize)
//    {
//        *unicodeStr= L'\0';
//        return unicodeStr;
//    } 
//
//    // Convert string from multi-byte to Unicode.
//    MultiByteToWideChar (CP_ACP, 0, multiByteStr, -1, unicodeStr, minSize); 
//    return unicodeStr;
//}
//
//LPSTR UnicodeToMByte(LPCWSTR unicodeStr, LPSTR multiByteStr, DWORD size)
//{
//    if (!unicodeStr || !multiByteStr)
//        return nullptr;
//
//    // Get the required size of the buffer that receives the multiByte string. 
//    DWORD minSize;
//    minSize = WideCharToMultiByte(CP_OEMCP,NULL,unicodeStr,-1,nullptr,0,nullptr,FALSE);
//    if(size < minSize)
//    {
//        *multiByteStr = '\0';
//        return multiByteStr;
//    }
//    // Convert string from Unicode to multi-byte.
//    WideCharToMultiByte(CP_OEMCP,NULL,unicodeStr,-1,multiByteStr,size,nullptr,FALSE);
//    return multiByteStr;
//}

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

void Split( std::string& str1, std::string& delimiter, std::vector<std::string>& Tokens)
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
