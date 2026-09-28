#include "Common.h"
#include "StrMap.h"

const char* StringMapGetKey(StringMap& map, int idx)
{
    int cnt=0;
    for( StringMapIt it = map.begin(); it != map.end(); it++, cnt++)
    {
        if (cnt==idx)
            return (*it).first.c_str();
    }
    return nullptr;
}
