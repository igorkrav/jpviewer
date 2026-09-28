#pragma once
#include <map>

#include "StrMap.h"

// default measurement units
#define DF_LENGTH           "mm"
#define DF_SPEED_LENGTH     "m"
#define DF_VOLUME           "ml"
#define DF_AREA             "mm2"
#define DF_TIME             "ms"
#define DF_MASS             "g"

class UnitConvert
{
protected:
    typedef struct _UNITCONVERT
    {
        const char* unitfrom;
        const char* unitto;
        double  modifyer;
//        bool    bCombined;      // pure measurement - "sm" - or combined - "sm/sec"
    } UNITCONVERT, *PUNITCONVERT;
    class Unitmod
    {
    public:
        Unitmod(const char* _unit, double _modifyer)
            : unit(_unit)
            , modifyer(_modifyer)
            , unitfrom(nullptr)
        {}
        Unitmod(const char* _unit, const char* _unitfrom, double _modifyer)
            : unit(_unit)
            , modifyer(_modifyer)
            , unitfrom(_unitfrom)
        {}

        const char* unit;
        const char* unitfrom;
        double  modifyer;
    };
public:
    UnitConvert(void);
    virtual ~UnitConvert(void);

    static double  Convert(double val, const char* unit, std::string& unitto);
    static double  Convert(double val, const char* unit, const char* unitto);
    static void Init();
    static void Close();
    static bool IsInit() { return m_map.size()>0;}
    static bool IsCompatible(const char* unit1, const char* unit2);

protected:
    static UNITCONVERT  m_unitconvert[];
    static UNITCONVERT  m_unitconvertFull[];

    typedef std::map<string, Unitmod*,stdstrless>   ConvMap;
    typedef std::map<string, Unitmod*,stdstrless>::iterator   ConvMapIt;

    static ConvMap  m_map;          // key - units_from
    static ConvMap  m_mapFull;      // combined key - units_from + units_to
};

