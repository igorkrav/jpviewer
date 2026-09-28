// Tools.h: interface for the KTools class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include <cctype>
#include <string>
#include <algorithm>


std::string CopyTrim(std::string &s);
std::string trim(const char* s);
std::string trim(std::string &s);
void Tolower(std::string &data);
double atof(const std::string &data);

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