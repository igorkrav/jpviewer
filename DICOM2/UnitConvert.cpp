#include "Common.h"
#include "UnitConvert.h"
#include "stdTools.h"
#include "ctools.h"

UnitConvert::ConvMap  UnitConvert::m_map;
UnitConvert::ConvMap  UnitConvert::m_mapFull;
/*
#define DF_LENGTH           "mm"
#define DF_SPEED_LENGTH     "m"

#define DF_VOLUME           "ml"
#define DF_AREA             "mm2"
#define DF_TIME             "ms"
#define DF_MASS             "g"
*/
UnitConvert::UNITCONVERT  UnitConvert::m_unitconvert[] =
{
    // linear
    { "cm", "mm",  10.0  },
    { "m", "mm", 1000.0  },
    // linear and speed
    { "mm/", "m",    0.001  },
    { "cm/", "m",    0.01  },
    // linear and speed
    //{ "mm", "cm",    0.1  },
    //{ "m",  "cm",    100.0  },
    // volume
    { "cm3", "ml", 1.0},
    { "mm3", "ml", 0.001  },
    // area
    { "cm2", "mm2", 100.0  },
    { "m2", "mm2", 1000000.0  },

    // time
    { "s"  , "ms" , 1000.0  },
    { "sec", "ms" , 1000.0  },
    { "seconds", "ms" , 1000.0  },

    // mass
    { "kg", "g", 0.001}
};

UnitConvert::UNITCONVERT  UnitConvert::m_unitconvertFull[] =
{
    // linear
    { "cm", "mm",   10.0  },
    { "m",  "mm", 1000.0  },
    { "mm", "cm",    0.1  },
    { "m",  "cm",  100.0  },
    { "mm",  "m",    0.001},
    { "cm",  "m",    0.01 },
    // linear and speed
    { "cm/", "mm",   10.0  },
    { "m/",  "mm", 1000.0  },
    { "mm/", "cm",    0.1  },
    { "m/",  "cm",  100.0  },
    { "mm/", "m",    0.001 },
    { "cm/", "m",    0.01  },
    // volume
    { "cm3", "ml", 1.0    },
    { "mm3", "ml", 0.001  },
    { "ml", "cm3", 1.0    },
    { "mm3","cm3", 0.001  },
    { "ml", "mm3", 1000.0 },
    { "cm3","mm3", 1000.0 },
    // area
    { "cm2", "mm2",     100.0  },
    { "m2",  "mm2", 1000000.0  },

    { "mm2", "cm2",     0.01  },
    { "mm2",  "m2", 0.000001  },

    // time
    { "s"  , "ms" , 1000.0  },
    { "sec", "ms" , 1000.0  },
    { "second", "ms", 1000.0  },
    { "seconds", "ms" , 1000.0  },

    // mass
    { "kg", "g", 0.001}
};


UnitConvert::UnitConvert(void)
{
}


UnitConvert::~UnitConvert(void)
{
}

double UnitConvert::Convert(double val, const char* _units, std::string& unitto)
{
    if (!IsInit())
        Init();

    bool    bCombined = false;
    std::string units = _units;
    Tolower(units);

    std::vector<std::string> spl;

    Split(units, '/', spl );

    if (spl.size()>1)
    {
        units = spl[0] + "/";
        bCombined = true;
    }

    if (m_map.find(units) != m_map.end())
    {
        val *= m_map[units]->modifyer;
        if (bCombined)
        {
            unitto = stdprintf("%-s/%-s", m_map[units]->unit, spl[1].c_str() );
        }
        else
            unitto = m_map[units]->unit;
    }
    else
    {
        unitto = _units;
    }

    return val;
}

double UnitConvert::Convert(double val, const char* _units, const char* _unitto)
{
    if (!IsInit())
        Init();

    bool    bCombined = false;

    std::vector<std::string> spl;
    std::string unitsfrom = _units;
    Split(unitsfrom, '/', spl );

    if (spl.size()>1)
    {
        unitsfrom = spl[0] + "/";
        bCombined = true;
    }

    std::vector<std::string> spl1;
    std::string unitto = _unitto;
    Split(unitto, '/', spl1 );

    if (spl1.size()>1)
    {
        unitto = spl1[0];
        bCombined = true;
    }

    std::string units = stdprintf( "%-s#%-s", unitsfrom.c_str(), unitto.c_str() );
    Tolower(units);

    if (m_mapFull.find(units) != m_mapFull.end())
    {
        val *= m_mapFull[units]->modifyer;
    }
    /*
    else
    {
        unitto = _units;
    }
    */

    return val;
}

void UnitConvert::Close()
{
    for (ConvMapIt itm=m_map.begin(); itm != m_map.end(); itm++)
    {
        delete (itm->second);
    }
    m_map.clear();

    for (ConvMapIt itm=m_mapFull.begin(); itm != m_mapFull.end(); itm++)
    {
        delete (itm->second);
    }
    m_mapFull.clear();
}

void UnitConvert::Init()
{
    int len = sizeof(m_unitconvert)/sizeof(UNITCONVERT);

    for (int i=0; i<len; i++)
    {
        std::string key = m_unitconvert[i].unitfrom;
        if (m_map.find(key) == m_map.end())
        {
            Unitmod* p = new Unitmod(m_unitconvert[i].unitto, m_unitconvert[i].modifyer);
            m_map[key] = p;
        }
    }

    len = sizeof(m_unitconvertFull)/sizeof(UNITCONVERT);

    for (int i=0; i<len; i++)
    {
        std::string key = stdprintf( "%-s#%-s", m_unitconvertFull[i].unitfrom, m_unitconvertFull[i].unitto );
        if (m_mapFull.find(key) == m_mapFull.end())
        {
            Unitmod* p = new Unitmod(m_unitconvertFull[i].unitto, m_unitconvertFull[i].unitfrom, m_unitconvertFull[i].modifyer);
            m_mapFull[key] = p;
        }
    }
}

bool UnitConvert::IsCompatible(const char* unit1, const char* unit2)
{
    std::string units = stdprintf( "%-s#%-s", unit1, unit2 );
    Tolower(units);

    return (m_mapFull.find(units) != m_mapFull.end());
}
