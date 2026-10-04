#pragma once
#include <string>
#include <map>
#include <list>
#include <limits.h>
#include <float.h>

class KDicomTag
{
public:
    // definitions
    enum VR
    {
        VR_SQ = 0x5351,

        VR_OB = 0x4F42,
        VR_LO = 0x4C4F,
        VR_SH = 0x5348,
        VR_CS = 0x4353,
        VR_LT = 0x4C54,
        VR_DT = 0x4454,
        VR_DS = 0x4453,
        VR_IS = 0x4953,
        VR_UT = 0x5554,
        VR_UL = 0x554C,
        VR_US = 0x5553,
        VR_UI = 0x5549,
        VR_TM = 0x544D,
        VR_AE = 0x4145,
        VR_PN = 0x504E,
        VR_SS = 0x5353,
        VR_SL = 0x534C,
        VR_FL = 'FL',   // 0x464c
        VR_FD = 'FD',    // 0x4644

//        VR_OB = 'OB',
//        VR_SQ = 'SQ',
        VR_UN = 'UN',       // 0x554E
//        VR_UT = 'UT',
        VR_OF = 'OF',
        VR_OW = 'OW',

//        VR_AE = 'AE',
        VR_AS = 'AS',
        VR_AT = 'AT',
//        VR_CS = 'CS',
        VR_DA = 'DA',
        VR_DS_ = 'DS',
//        VR_DT = 'DT',
//        VR_FD = 'FD',
//        VR_FL = 'FL',
//        VR_IS = 'IS',
//        VR_LO = 'LO',
//        VR_LT = 'LT',
//        VR_PN = 'PN',
//        VR_SH = 'SH',
//        VR_SL = 'SL',
//        VR_SS = 'SS',
        VR_ST = 'ST',
//        VR_TM = 'TM',
//        VR_UI = 'UI',
//        VR_US = 'US',
//        VR_UL = 'UL'
    };
    // consts
    static const int    INT_NOVALUE;
    static const DWORD  UINT_NOVALUE;
    static const double DBL_NOVALUE;

    enum TagType
    {
        tag_none,
        tag_str,
        tag_uintv,
        tag_ushortv,
        tag_intv,
        tag_shortv,
        tag_dblv,
        tag_buf,
        tag_node,
        tag_last = 0xDAF0AC7
    };

public:

    // constructors
    KDicomTag();
    KDicomTag(DWORD tag, TagType type, DWORD vr, BYTE* pBuffer, int length);
    KDicomTag(DWORD tag, TagType type, DWORD vr, const char* val, int vali, DWORD valui, double valdb);
    KDicomTag(DWORD tag, TagType type, DWORD vr, const char* val);
    KDicomTag(DWORD tag, TagType type, DWORD vr, int val);
    KDicomTag(DWORD tag, TagType type, DWORD vr, DWORD val, bool bDw);      // to distinguish between int and DWORD values
    KDicomTag(DWORD tag, TagType type, DWORD vr, double val, const char* strval);

    // Rule of 5: declare/correct all special member functions
    KDicomTag(const KDicomTag& other);
    KDicomTag(KDicomTag&& other) noexcept;
    KDicomTag& operator=(const KDicomTag& other);
    KDicomTag& operator=(KDicomTag&& other) noexcept;
    virtual ~KDicomTag(void);

    static DWORD GetVR( DWORD vr );

    static const int    IntNoval()  noexcept { return INT_NOVALUE; }
    static const DWORD  UIntNoval() noexcept { return UINT_NOVALUE; }
    static const double DblNoval()  noexcept { return DBL_NOVALUE; }

    DWORD  tag() const noexcept { return m_tag; }
    DWORD  VR()  const noexcept { return m_vr; }

    TagType getType() const noexcept { return m_type; }

    const char* tagstr();
    const char* VRstr();
    int   length() const noexcept { return m_length; }

    void setBuffer(BYTE* pBuffer, int length);

    bool IsInt()    const noexcept { return (m_iVal < INT_MAX); }
    bool IsDW()     const noexcept { return (m_dwVal < UINT_MAX); }
    bool IsDouble() const noexcept { return (m_dbVal < DBL_MAX); }
    bool isBuffer() const noexcept { return (nullptr != m_pBuffer); }

    DWORD  tagvaldw();
    int    tagvali();
    double tagvaldb();
    BYTE*  tagbuffer() const noexcept { return m_pBuffer; }
    const char* tagvals() noexcept;
    std::string& tagvalstr() noexcept;

    static void Init();

protected:
    // vars
    static int  m_refCount;
    static std::map<DWORD,DWORD> m_VRs;
    static std::list<DWORD> m_tags;

    DWORD   m_tag;
    DWORD   m_vr;
    int     m_length;
    BYTE*   m_pBuffer;

    std::string m_tagstr;
    std::string m_vrstr;

    std::string m_strValue;
    int     m_iVal;
    DWORD   m_dwVal;

    double  m_dbVal;

    TagType m_type;
};

template <class T> class KTree;

typedef KTree<KDicomTag> KDcmTree;
