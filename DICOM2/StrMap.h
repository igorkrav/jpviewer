#pragma once
#include <string>
#include <map>

#ifdef _MSC_VER
#include <string.h>
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

using namespace std;


class stdstrless {
   public:
      bool operator() (string first, string second ) const  { 
         return (strcasecmp(first.c_str(),second.c_str()) < 0);
      }
};

typedef map<string, string,stdstrless>   StringMap;
typedef map<string, string,stdstrless>::iterator   StringMapIt;

const char* StringMapGetKey(StringMap& map, int idx);
