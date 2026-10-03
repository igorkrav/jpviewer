#include "Common.h"
#include <cstring>
#include <string.h>
#include <limits.h>
#include "DicomTag.h"
#include "stdTools.h"
#include "ctools.h"

const int    KDicomTag::INT_NOVALUE  = INT_MAX;
const DWORD  KDicomTag::UINT_NOVALUE = UINT_MAX;
const double KDicomTag::DBL_NOVALUE  = DBL_MAX;
int   KDicomTag::m_refCount = 0;
std::map<DWORD,DWORD> KDicomTag::m_VRs;

KDicomTag::KDicomTag()
    : m_iVal(INT_NOVALUE)
    , m_type(tag_last)
    , m_dwVal(UINT_NOVALUE)
    , m_dbVal(DBL_NOVALUE)
    , m_length(0)
    , m_tag(0)
    , m_vr(0)
    , m_pBuffer(nullptr)
{
    if (!m_refCount)
        Init();
    m_refCount++;
}

KDicomTag::KDicomTag(DWORD tag, TagType type, DWORD vr, const char* val, int vali, DWORD valui, double valdb)
    : m_tag(tag)
    , m_type(type)
    , m_vr(vr)
    , m_iVal(vali)
    , m_dwVal(valui)
    , m_dbVal(valdb)
    , m_length(0)
    , m_pBuffer(nullptr)
{
    if (!m_refCount)
        Init();
    m_refCount++;
}

KDicomTag::KDicomTag(DWORD tag, TagType type, DWORD vr, BYTE* pBuffer, int length)
    : m_tag(tag)
    , m_type(type)
    , m_vr(vr)
    , m_iVal(INT_NOVALUE)
    , m_dwVal(UINT_NOVALUE)
    , m_dbVal(DBL_NOVALUE)
    , m_length(length)
    , m_pBuffer(pBuffer)
{
    if (pBuffer != nullptr && length > 0)
    {
        m_length = length;
        m_pBuffer = new BYTE[m_length];
        std::memcpy(m_pBuffer, pBuffer, m_length);
    }
    if (!m_refCount)
        Init();
    m_refCount++;
}

KDicomTag::KDicomTag(DWORD tag, TagType type, DWORD vr, const char* val)
    : m_tag(tag)
    , m_type(type)
    , m_vr(vr)
    , m_iVal(INT_NOVALUE)
    , m_dwVal(UINT_NOVALUE)
    , m_dbVal(DBL_NOVALUE)
    , m_length(0)
    , m_pBuffer(nullptr)
{
    if (!m_refCount)
        Init();
    m_refCount++;

    m_strValue = trim( val );
    m_length = static_cast<int> (m_strValue.length());
}

KDicomTag::KDicomTag(DWORD tag, TagType type, DWORD vr, int val)
    : m_tag(tag)
    , m_type(type)
    , m_vr(vr)
    , m_iVal(val)
    , m_dwVal(UINT_NOVALUE)
    , m_dbVal(DBL_NOVALUE)
    , m_length(0)
    , m_pBuffer(nullptr)
{
    if (!m_refCount)
        Init();
    m_refCount++;
    // init string value
    m_strValue = stdprintf( "%-d",  val );
}
KDicomTag::KDicomTag(DWORD tag, TagType type, DWORD vr, DWORD val, bool bDw)      // to distinguish between int and DWORD values
    : m_tag(tag)
    , m_type(type)
    , m_vr(vr)
    , m_iVal(INT_NOVALUE)
    , m_dwVal(val)
    , m_dbVal(DBL_NOVALUE)
    , m_length(0)
    , m_pBuffer(nullptr)
{
    if (!m_refCount)
        Init();
    m_refCount++;
    m_strValue = stdprintf( "%-u",  val );
}
KDicomTag::KDicomTag(DWORD tag, TagType type, DWORD vr, double val, const char* strval)
    : m_tag(tag)
    , m_type(type)
    , m_vr(vr)
    , m_iVal(INT_NOVALUE)
    , m_dwVal(UINT_NOVALUE)
    , m_dbVal(val)
    , m_length(0)
    , m_pBuffer(nullptr)
{
    if (!m_refCount)
        Init();
    m_refCount++;
    
    if ((strval != nullptr) && strlen(strval) > 0)
        m_strValue = strval;
    else
        m_strValue = stdprintf( "%-f",  val );
}

// Copy constructor
KDicomTag::KDicomTag(const KDicomTag& other)
    : m_tag(other.m_tag)
    , m_type(other.m_type)
    , m_vr(other.m_vr)
    , m_iVal(other.m_iVal)
    , m_dwVal(other.m_dwVal)
    , m_dbVal(other.m_dbVal)
    , m_length(other.m_length)
    , m_pBuffer(nullptr)
    , m_tagstr(other.m_tagstr)
    , m_vrstr(other.m_vrstr)
    , m_strValue(other.m_strValue)
{
    if (other.m_pBuffer != nullptr)
    {
        m_pBuffer = new BYTE[m_length];
        std::memcpy(m_pBuffer, other.m_pBuffer, m_length);
    }
    if (!m_refCount)
        Init();
    m_refCount++;
}

// Move constructor
KDicomTag::KDicomTag(KDicomTag&& other) noexcept
    : m_tag(other.m_tag)
    , m_type(other.m_type)
    , m_vr(other.m_vr)
    , m_iVal(other.m_iVal)
    , m_dwVal(other.m_dwVal)
    , m_dbVal(other.m_dbVal)
    , m_length(other.m_length)
    , m_pBuffer(other.m_pBuffer)
    , m_tagstr(std::move(other.m_tagstr))
    , m_vrstr(std::move(other.m_vrstr))
    , m_strValue(std::move(other.m_strValue))
{
    other.m_pBuffer = nullptr;
    other.m_length = 0;
    if (!m_refCount)
        Init();
    m_refCount++;
}

// Copy assignment
KDicomTag& KDicomTag::operator=(const KDicomTag& other)
{
    if (this != &other)
    {
        // Clean up existing buffer
        delete[] m_pBuffer;
        
        // Copy all member variables
        m_tag = other.m_tag;
        m_type = other.m_type;
        m_vr = other.m_vr;
        m_iVal = other.m_iVal;
        m_dwVal = other.m_dwVal;
        m_dbVal = other.m_dbVal;
        m_length = other.m_length;
        m_tagstr = other.m_tagstr;
        m_vrstr = other.m_vrstr;
        m_strValue = other.m_strValue;
        
        // Deep copy buffer
        if (other.m_pBuffer != nullptr)
        {
            m_pBuffer = new BYTE[m_length];
            std::memcpy(m_pBuffer, other.m_pBuffer, m_length);
        }
        else
        {
            m_pBuffer = nullptr;
        }
    }
    return *this;
}

// Move assignment
KDicomTag& KDicomTag::operator=(KDicomTag&& other) noexcept
{
    if (this != &other)
    {
        // Clean up existing buffer
        delete[] m_pBuffer;
        
        // Move all member variables
        m_tag = other.m_tag;
        m_type = other.m_type;
        m_vr = other.m_vr;
        m_iVal = other.m_iVal;
        m_dwVal = other.m_dwVal;
        m_dbVal = other.m_dbVal;
        m_length = other.m_length;
        m_pBuffer = other.m_pBuffer;
        m_tagstr = std::move(other.m_tagstr);
        m_vrstr = std::move(other.m_vrstr);
        m_strValue = std::move(other.m_strValue);
        
        // Clear source object
        other.m_pBuffer = nullptr;
        other.m_length = 0;
    }
    return *this;
}

KDicomTag::~KDicomTag(void)
{
    delete [] m_pBuffer;
}

const char* KDicomTag::tagstr()
{
    if (m_tagstr.empty())
        m_tagstr = stdprintf("%04x:%04x", m_tag>>16, m_tag & 0xffff);
    return m_tagstr.c_str();
}

const char* KDicomTag::VRstr()
{
    if (m_vrstr.empty())
        m_vrstr = stdprintf("%c%c", m_vr>>8, m_vr & 0xff);
    return m_vrstr.c_str();
}

void KDicomTag::setBuffer(BYTE* pBuffer, int length)
{
    //m_pBuffer = pBuffer;
    if (pBuffer != nullptr && length > 0)
    {
        m_length = length;
        m_pBuffer = new BYTE[m_length];
        std::memcpy(m_pBuffer, pBuffer, m_length);
    }
}

int KDicomTag::tagvali()
{
    if (IsInt())
        return m_iVal;

    return INT_NOVALUE;
}

DWORD KDicomTag::tagvaldw()
{
    if (IsDW())
        return m_dwVal;

    return UINT_NOVALUE;
}

double KDicomTag::tagvaldb()
{
    if (IsDouble())
        return m_dbVal;

    return DBL_NOVALUE;
}

const char* KDicomTag::tagvals() noexcept
{
    if (m_strValue.empty())
        m_strValue = "";
    return m_strValue.c_str();
}
std::string& KDicomTag::tagvalstr() noexcept
{
    return m_strValue;
}

DWORD KDicomTag::GetVR( DWORD vr )
{
    if (m_VRs.find(vr) != m_VRs.end())
        return m_VRs.at(vr);
    return VR_UN;
}
