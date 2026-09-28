//
//////////////////////////////////////////////////////////////////////

#include "Common.h"
#include "stdTools.h"

std::string trim(const char* s)
{
    std::string data = s;

    return trim(data);
}

std::string CopyTrim(std::string &s)
{
    std::string data = s;

    return trim(data);
}

std::string trim(std::string &s)
{
   auto wsfront=std::find_if_not(s.begin(),s.end(),[](unsigned char c){return std::isspace(c);});
   auto wsback=std::find_if_not(s.rbegin(),s.rend(),[](unsigned char c){return std::isspace(c);}).base();
   return (wsback<=wsfront ? std::string() : std::string(wsfront,wsback));
}

void Tolower(std::string &data)
{
    std::transform(data.begin(), data.end(), data.begin(), ::tolower);
}

double atof(const std::string &data)
{
    std::string _data = trim(data.c_str());

    return atof(_data.c_str());
}

// Replace va_start/va_end with variadic template
