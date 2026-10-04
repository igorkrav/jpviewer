#include "Common.h"
#include <string.h>
#include <limits.h>
#include <cstring>
#include <string>
#include <stdexcept>

#include "Parser.h"
#include "memstream.h"
#include "DicomTag.h"
#include "Tree.h"
#include "DcmDict.h"
#include "DICTION.H"
#include "ImageData.h"
#include <iostream>
#include <iomanip>
#include "ctools.h"

int KParser::m_level = 0;     // recursion level

KParser::KParser(void) noexcept
    : m_lEndian(true)
    , m_pStream(nullptr)
    , m_tree(nullptr)
    , m_curLevel(m_level)
    , m_buffer(nullptr)
    , m_tag(0)
    , m_elementLength(0)
    , m_tagType(KDicomTag::tag_none)
    , m_intValue(INT_MAX)
    , m_uintValue(UINT_MAX)
    , m_dblValue(DBL_MAX)
    , m_VRstate(VRundef)
    , m_counter(0)
    , m_baseOffset(0)
    , m_vr(0)
    , m_pBufValue(nullptr)
    , isPresentation(false)
    , isReport(false)
    , isWform(false)
    , frameCount(0)
    , dcmType(dcmFileType::dftNonDcm)
    , m_image()
    , isImage(false)
{
}

KParser::KParser(const char* fname)
    : m_lEndian(true)
    , m_pStream(nullptr)
    , m_tree(nullptr)
    , m_curLevel(m_level)
    , m_buffer(nullptr)
    , m_tag(0)
    , m_elementLength(0)
    , m_tagType(KDicomTag::tag_none)
    , m_intValue(INT_MAX)
    , m_uintValue(UINT_MAX)
    , m_dblValue(DBL_MAX)
    , m_VRstate(VRundef)
    , m_counter(0)
    , m_baseOffset(0)
    , isPresentation(false)
    , isReport(false)
    , isWform(false)
    , frameCount(0)
    , dcmType(dcmFileType::dftNonDcm)
    , m_image()
    , isImage(false)
{
    m_pStream = std::make_unique<KMemstream>( fname );

    if (isRoot())
        m_tree = new DicomTree();
}

KParser::KParser(PBYTE pBuffer, int length, DWORD m_vr, bool m_lEndian, int baseOffset)
    : m_lEndian(m_lEndian)
    , m_vr(m_vr)
    , m_tree(nullptr)
    , m_curLevel(m_level)
    , m_buffer(pBuffer)
    , m_tag(0)
    , m_elementLength(0)
    , m_tagType(KDicomTag::tag_none)
    , m_intValue(INT_MAX)
    , m_uintValue(UINT_MAX)
    , m_dblValue(DBL_MAX)
    , m_VRstate(VRundef)
    , m_counter(0)
    , m_baseOffset(baseOffset)
    , isPresentation(false)
    , isReport(false)
    , isWform(false)
    , frameCount(0)
    , dcmType(dcmFileType::dftNonDcm)
    , m_image()
    , isImage(false)
{
    m_pStream = std::make_unique<KMemstream>( pBuffer, length, m_lEndian);
    if (isRoot())
    {
        m_tree = new DicomTree();
    }
}

KParser::~KParser(void)
{
    // delete tree only for root
    if (isRoot())
        delete m_tree;
}

int KParser::Parse(DicomTree* pNode)
{
    if (isRoot())
    {
        if (!GetHeader())
            return -1;
    }
    else
        m_tree = pNode;
    m_level++;

    const bool res = ReadDcm();

    m_level--;

    // read some tags
    if (isRoot())
    {
        FillInfo();
    }

    if (res)
        return m_pStream->getPointer();
    return m_pStream->getLength();
}

int KParser::ParseImage(DicomTree* pNode)
{
    m_tree = pNode;

    m_level++;

    const bool res = ReadImage();

    m_level--;

    if (res)
        return m_pStream->getPointer();
    return m_pStream->getLength();
}

bool KParser::ReadDcm()
{
    bool res = true;

    bool bParse = true;
    while((!m_pStream->isEOF()) && bParse)
    {
        m_tag = GetNextTag();

        if(m_tag <= 0) // || m_tag == 0x7FE00010)
            break;

        switch (m_vr)
        {
            // process sequence
        case KDicomTag::VR_SQ:    // (0x5351 == m_vr)
            {
                //*
                //Console.WriteLine();
                // PrintTag();

                m_tagType = KDicomTag::tag_node;
                KDicomTag* dcmTag = CreateTag();
                DicomTree* node = AddTag(dcmTag);

                int len=0;
                PBYTE buf = GetTagBuffer(m_elementLength, len);
                if (buf != nullptr)
                {
                    KParser* tg = new KParser(buf, len, m_vr, m_lEndian, m_baseOffset + m_pStream->getPointer());
                    int sequenceLen = tg->Parse(node);

                    delete tg;
                    //Console.WriteLine();
                    if (sequenceLen>0)
                        m_pStream->skip(sequenceLen);
                    continue;
                }
                // */
            }
            break;
            // process OB - image or other buffer
        case KDicomTag::VR_OB:    // (0x4F42 == m_vr) Stream of BYTEs
        case KDicomTag::VR_OW:    // (0x5742 == m_vr) Stream of WORDs
            {
                if (DcmDict::D_PIXEL_DATA == m_tag)
                {
                    int bufLen = m_elementLength;
                    PBYTE buf = GetTagBuffer(m_elementLength, bufLen);
                    if (buf != nullptr)
                    {
                        isImage = true;
                        m_tagType = KDicomTag::tag_buf;
                        KDicomTag* dcmTag = CreateTag();
                        DicomTree* node = AddTag(dcmTag);

                        KParser* tg = new KParser(buf, bufLen, m_vr, m_lEndian, m_baseOffset + m_pStream->getPointer());
                        const int sequenceLen = tg->ParseImage(node);
                        delete tg;
                        if (node && node->size() < 1) {
                            // set buffer
                            dcmTag->setBuffer(buf, bufLen);
                        }
                        if (sequenceLen>0)
                            m_pStream->skip(sequenceLen);
                        continue;
                    }
                }
            }
            break;
        }

        switch(m_tag)
        {
        case DcmDict::TRANSFER_SYNTAX:
            {
                //std::
                m_pStream->getString( m_strValue, m_elementLength);
                m_tagType = KDicomTag::tag_str;

            KDicomTag* dcmTag = CreateTag();

            if(dcmTag->tagvalstr().substr(0,5).compare("1.2.2") == 0)
                m_lEndian = false;

            const DicomTree* node = AddTag(dcmTag);
            }
            break;
        case DcmDict::D_SQ00:
            //Console.WriteLine( );
            {
                //KDicomTag* dcmtag = CreateTag(m_tag, m_vr, "0xfffee000", m_elementLength);

                int taglen = (int)(m_pStream->getLength() - m_pStream->getPointer());
                if (m_elementLength > 0)
                    taglen = m_elementLength;

                int bufLen = m_elementLength;
                PBYTE buf = GetTagBuffer(m_elementLength, bufLen);
                if (buf != nullptr)
                {
                    KDicomTag* t1 = CreateTag();
                    DicomTree* node1 = AddTag(t1);

                    KParser* tg = new KParser(buf, bufLen, m_vr, m_lEndian, m_baseOffset + m_pStream->getPointer());
                    const int sequenceLen = tg->Parse(node1);
                    delete tg;
                    if (sequenceLen>0)
                        m_pStream->skip(sequenceLen);
                    continue;
                }
            }
            break;

        case DcmDict::D_SQdd:  // Sequence Delimitation Item
            {
                //Console.WriteLine( );
                KDicomTag* dcmtag = CreateTag(m_tag, m_vr, "0xfffee0dd", m_elementLength);
                AddTag(dcmtag);

                // end of m_tag by 0xfffee0dd
                bParse = false;
                continue;
            }
            //break;
        case DcmDict::D_SQ0d:  // Sequence Delimitation Item
            {
                //Console.WriteLine( );
                KDicomTag* dcmtag = CreateTag(m_tag, m_vr, "0xfffee00d", m_elementLength);
                AddTag(dcmtag);

                // end of tag by 0xfffee0dd
                bParse = false;
                //continue;
            }
            break;

        default:
            bParse = ParseTag();
            break;
        }
        //PrintTag();

        if (m_pStream->getPointer() >= m_pStream->getLength())
            bParse = false;
    }

    return res;
}

bool KParser::ReadImage()
{
    bool res = true;

    bool bParse = true;
    while ((!m_pStream->isEOF()) && bParse)
    {
        m_tag = GetNextTag();

        if (m_tag <= 0) { // || m_tag == 0x7FE00010)
            res = false;
            break;
        }

        switch (m_tag)
        {
        case DcmDict::D_SQ00:
        {
            int taglen = (int)(m_pStream->getLength() - m_pStream->getPointer());
            if (m_elementLength > 0)
                taglen = m_elementLength;

            int bufLen = m_elementLength;
            PBYTE buf = GetTagBuffer(m_elementLength, bufLen);
            if (buf != nullptr && bufLen > 0)
            {
                m_pBufValue = new BYTE[bufLen];
                std::memcpy(m_pBufValue, buf, bufLen);

                KDicomTag* t1 = CreateTag();
                AddTag(t1);

                if (bufLen > 0)
                    m_pStream->skip(bufLen);
                continue;
            }
        }
            break;

        case DcmDict::D_SQdd:  // Sequence Delimitation Item
        {
            KDicomTag* dcmtag = CreateTag(m_tag, m_vr, "0xfffee0dd", m_elementLength);
            AddTag(dcmtag);

            // end of m_tag by 0xfffee0dd
            bParse = false;
            continue;
        }
        break;

        default:
            bParse = false;
            res = false;
            break;
        }

        if (m_pStream->getPointer() >= m_pStream->getLength())
            bParse = false;
    }

    return res;
}

bool KParser::ParseTag()
{
    bool res = true;
    if (m_pStream->getPointer() + m_elementLength <= m_pStream->getLength())
    {
        GetValue();

        // !!!
        // KDicomTag* dcmTag = CreateTag(m_tag, m_vr, m_strValue.c_str(), m_elementLength);
        KDicomTag* dcmTag = CreateTag();

        AddTag(dcmTag);
    }
    else
    {
        res = false;
    }
    return res;
}
DicomTree* KParser::AddTag(KDicomTag* pDcmTag)
{
    if (!pDcmTag)
        return nullptr;

    m_counter++;
    auto node = m_tree->AddChild(pDcmTag);
    //DicomTree* n = dynamic_cast<DicomTree*>( node );
    DicomTree* n = static_cast<DicomTree*>( node );
    return n;
}

KDicomTag* KParser::CreateTag()
{
    KDicomTag* newtag = nullptr;

    const KDicomTag::TagType tagType = (KDicomTag::TagType) m_tagType;

    switch(m_tagType)
    {
    case KDicomTag::tag_dblv:
        newtag = new KDicomTag( m_tag, tagType, m_vr, m_dblValue, m_strValue.c_str());
        break;
    case KDicomTag::tag_intv:
    case KDicomTag::tag_shortv:
        newtag = new KDicomTag( m_tag, tagType, m_vr, m_intValue);
        break;
    case KDicomTag::tag_uintv:
    case KDicomTag::tag_ushortv:
        newtag = new KDicomTag( m_tag, tagType, m_vr, m_uintValue, true);
        break;
    case KDicomTag::tag_str:
        newtag = new KDicomTag( m_tag, tagType, m_vr, m_strValue.c_str());
        break;
    case KDicomTag::tag_buf:
        newtag = new KDicomTag( m_tag, tagType, m_vr, m_pBufValue, m_elementLength);
        break;
    case KDicomTag::tag_node:
        newtag = new KDicomTag( m_tag, tagType, m_vr, m_pBufValue, m_elementLength);
        break;
    default:
        // print unknown tag type
        break;
    }

    return newtag;
}


KDicomTag* KParser::CreateTag(DWORD tag, DWORD vr, const char* strval, int length)
{
    KDicomTag* newtag = new KDicomTag( tag, (KDicomTag::TagType) m_tagType, vr, strval );

    return newtag;
}

/*
KDicomTag* KParser::CreateTag(DWORD tag, DWORD vr, DWORD val, bool isDW)
{
    KDicomTag* newtag = new KDicomTag( tag, vr, val, isDW);

    return newtag;
}

KDicomTag* KParser::CreateTag(DWORD tag, DWORD vr, int   val)
{
    KDicomTag* newtag = new KDicomTag( tag, vr, val);

    return newtag;
}

KDicomTag* KParser::CreateTag(DWORD tag, DWORD vr, double val)
{
    KDicomTag* newtag = new KDicomTag( tag, vr, val);

    return newtag;
}
// */

const char* KParser::GetValueAsStr()
{
    switch (m_tagType)
    {
    case KDicomTag::tag_str:
        return m_strValue.c_str();

    case KDicomTag::tag_shortv:
    case KDicomTag::tag_intv:
        m_strValue = stdprintf("%-d(%08x)", m_intValue );
        break;

    case KDicomTag::tag_ushortv:
    case KDicomTag::tag_uintv:
        m_strValue = stdprintf("%-d(%08x)", m_uintValue );
        break;
    }

    return m_strValue.c_str();
}

PBYTE KParser::GetTagBuffer(int length,int& outLength)
{
    if (!m_pStream)
    {
        // Stream should be non-null
        return nullptr;
    }

    if (length < 0)
    {
        length = m_pStream->getLength() - m_pStream->getPointer();
    }

    PBYTE pbuf = m_pStream->getBuffer();

    if (m_pStream->getPointer() + length > m_pStream->getLength())
    {
        return nullptr;
    }

    pbuf += m_pStream->getPointer();
    m_tagType = KDicomTag::tag_buf;

    outLength = length;

    return pbuf;
}

void KParser::GetValue()
{
    switch (m_vr)
    {
        // strings
    case KDicomTag::VR_AS:
    case KDicomTag::VR_SH:
    case KDicomTag::VR_ST:
    case KDicomTag::VR_LO:
    case KDicomTag::VR_CS:

    case KDicomTag::VR_LT:
    case KDicomTag::VR_UT:

    case KDicomTag::VR_IS:

    case KDicomTag::VR_UI:
    case KDicomTag::VR_TM:
    case KDicomTag::VR_AE:
    case KDicomTag::VR_PN:

    case KDicomTag::VR_DT: // date-time
    case KDicomTag::VR_DA: // date
        if (m_pStream->getString(m_strValue, m_elementLength ))
            m_tagType = KDicomTag::tag_str;
        break;
    case KDicomTag::VR_UN:
        {
            int bufLen = m_elementLength;
            const PBYTE pb = GetTagBuffer(m_elementLength, bufLen);

            if (pb)
            {
                m_tagType = KDicomTag::tag_buf;
                m_pBufValue = new BYTE[bufLen];
                std::memcpy(m_pBufValue, pb, bufLen);
            }
            Skip(bufLen);
        }
        break;

    case KDicomTag::VR_DS: // integers as string
        if (m_pStream->getString(m_strValue, m_elementLength ))
        {
            m_tagType = KDicomTag::tag_str;
            // try int
            const int pos = (int)( m_strValue.find('.'));
            if (pos >= 0)
            {
                try {
                    size_t idx = 0;
                    const double value = std::stod(m_strValue, &idx);
                    m_tagType = KDicomTag::tag_dblv;
                    m_dblValue = value;
                }
                catch (const std::invalid_argument&) {
                    m_dblValue = KDicomTag::DblNoval();
                }
                catch (const std::out_of_range&) {
                    m_dblValue = KDicomTag::DblNoval();
                }
            }
            else {
                try {
                    size_t idx = 0;
                    int value = std::stoi(m_strValue, &idx);
                    if (value < 0) {
                        m_tagType = KDicomTag::tag_intv;
                        m_intValue = value;
                    }
                    else
                    {
                        m_tagType = KDicomTag::tag_intv;
                        m_intValue = value;
                        m_uintValue = value;
                    }
                }
                catch (const std::invalid_argument&) {
                }
                catch (const std::out_of_range&) {
                }
            }
        }
        break;
        // numbers
    case KDicomTag::VR_AT:
    case KDicomTag::VR_UL:
        m_uintValue = (DWORD) m_pStream->getInt();
        m_tagType = KDicomTag::tag_uintv;
        if (m_elementLength > 4)
        {
            Skip(m_elementLength - 4);
        }
        break;

    case KDicomTag::VR_US:
        m_uintValue = (DWORD) m_pStream->getShort();
        if (m_elementLength > 2)
        {
            Skip(m_elementLength - 2);
        }

        m_tagType = KDicomTag::tag_ushortv;
        break;

    case KDicomTag::VR_SL:
        m_intValue = m_pStream->getInt();
        m_tagType = KDicomTag::tag_intv;
        if (m_elementLength > 4)
        {
            Skip(m_elementLength - 4);
        }
        break;

    case KDicomTag::VR_SS:
        m_intValue = m_pStream->getShort();
        m_tagType = KDicomTag::tag_shortv;
        if (m_elementLength > 2)
        {
            Skip(m_elementLength - 2);
        }
        break;

    case KDicomTag::VR_FL:
        m_dblValue = m_pStream->getFloat();
        m_tagType = KDicomTag::tag_dblv;
        if (m_elementLength > 4)
        {
            Skip(m_elementLength - 4);
        }
        break;

    case KDicomTag::VR_FD:
        m_dblValue = m_pStream->getDouble();
        m_tagType = KDicomTag::tag_dblv;
        if (m_elementLength > 8)
        {
            Skip(m_elementLength - 8);
        }
        break;
    case KDicomTag::VR_OB:
    case KDicomTag::VR_OW:
        m_tagType = KDicomTag::tag_buf;
        m_pBufValue = new BYTE[m_elementLength];
        m_pStream->readFully( (char*) m_pBufValue, m_elementLength);

        break;

    default:
        Skip(m_elementLength);
        break;
    }
}

void KParser::FillInfo()
{
    Modality = GetTagValue(TAG_MODALITY);
    //frameCount   = GetTagValueUI(TAG_NUMBER_OF_FRAMES);
    std::string nframes = GetTagValue(TAG_NUMBER_OF_FRAMES);
    if (!nframes.empty()) {
        frameCount = std::stoi(nframes);
    }
    dcmType = dcmFileType::dftImage;

    // create ImageData object
    if (IsImage()) {
        DicomTree* image = FindTag(TAG_PIXEL_DATA);
        if (image) {
            m_image = std::make_unique<ImageData>(image, FrameCount());
        }
    }

    if (m_image != nullptr) {
        m_image->setTransf_sntx(GetTagValue(TAG_TRANSFER_SYNTAX_UID));
        m_image->setPhotom_intr(GetTagValue(TAG_PHOTOMETRIC_INTERPRETATION));
        m_image->setPlanar_confg(GetTagValueUI(TAG_PLANAR_CONFIGURATION));
        m_image->setPixel_repr(GetTagValueUI(TAG_PIXEL_REPRESENTATION));
        m_image->setSamples_per_pixel(GetTagValueUI(TAG_SAMPLES_PER_PIXEL));
        m_image->setBits_allocated(GetTagValueUI(TAG_BITS_ALLOCATED));
        m_image->setBits_stored(GetTagValueUI(TAG_BITS_STORED));
        m_image->setHigh_bit(GetTagValueUI(TAG_HIGH_BIT));
        m_image->setWidth ( GetTagValueUI(TAG_COLUMNS));
        m_image->setHeight ( GetTagValueUI(TAG_ROWS));
        // set default values according bits per color
        int defWW = DcmDict::DefWindowWidth;
        int defWC = DcmDict::DefWindowCenter;
        if (m_image->getBits_stored() > 8) {
            defWW = (1 << m_image->getBits_stored()) - 1;
            defWC = defWW/2;
        }
        m_image->setWWidth( GetTagValueI(TAG_WINDOW_WIDTH,   defWW));
        m_image->setWCenter( GetTagValueI(TAG_WINDOW_CENTER, defWC));
        m_image->setPaddingValue( GetTagValueN(TAG_PIXEL_PADDING_VALUE, 0));
        m_image->setSmallestVal( GetTagValueUI(TAG_SMALLEST_IMAGE_PIXEL_VALUE, 0));
        uint32_t largest = 256;
        if (m_image->getBits_stored() > 0) {
            largest = (1 << m_image->getBits_stored())-1;
        }
        m_image->setLargestVal( GetTagValueUI(TAG_LARGEST_IMAGE_PIXEL_VALUE, largest));
    }

    if (strcasecmp(Modality.c_str(), "CT") == 0)
        RescaleType = "HU";
    else if (strcasecmp(Modality.c_str(), "PR") == 0)
    {
        isPresentation = true;
        dcmType = dcmFileType::dftPContext;
    }
    else if (strcasecmp(Modality.c_str(), "SR") == 0 ||
        strcasecmp(Modality.c_str(), "KO") == 0)
    {
        isReport = true;
        dcmType = dcmFileType::dftReport;
    }

    else if (strcasecmp(Modality.c_str(), "ECG") == 0 ||
        strcasecmp(Modality.c_str(), "HD") == 0)
    {
        isWform = true;
        dcmType = dcmFileType::dftWave;
    }
}

void KParser::ResetValues()
{
    m_tagType = KDicomTag::tag_none;
    m_pBufValue = nullptr;
    m_strValue.clear();
    m_intValue  = KDicomTag::IntNoval();
    m_uintValue = KDicomTag::UIntNoval();
    m_dblValue  = KDicomTag::DblNoval();
    m_vr = 0;
}

void KParser::Skip(int n)
{
    m_pStream->skip(n);
}

DWORD KParser::GetNextTag()
{
    ResetValues();

    int groupWord = m_pStream->getShort();

    if (groupWord < 0)
    { return 0xffffffff; }
    if (groupWord == 2048 && !m_lEndian)
    {
        m_pStream->skip(-2);
        groupWord = m_pStream->getShort();
    }
    int elementWord = m_pStream->getShort();
    DWORD tag = ((DWORD) groupWord << 16) | (DWORD) elementWord;
    m_tag = tag;

    m_elementLength = GetTagLength();

    if(m_elementLength < 0 && m_elementLength != -1)
    {
        //Log.LogClass.Write( " !!! Negative element Length " );
        m_elementLength = 0;
        // return 0;
    }

    if (elementWord == 0 && groupWord != 2)
        m_vr = KDicomTag::VR_UL;      // VR_UL
    else if (m_elementLength > m_pStream->getRestLength())
        m_elementLength = 0;

    return tag;
}

int KParser::GetTagLength()
{
    const int b0 = m_pStream->getByte();
    const int b1 = m_pStream->getByte();
    const int b2 = m_pStream->getByte();
    const int b3 = m_pStream->getByte();

    int len = 0;

    if (VRimplicit == m_VRstate)
    {
        m_vr = FindVR(m_tag);
    }
    else
    {
        m_vr = (b0 << 8) | b1;
    }
    switch (m_vr)
    {
    case KDicomTag::VR_OW:
    case KDicomTag::VR_OB:
    case KDicomTag::VR_SQ:
    case KDicomTag::VR_UN:
    case KDicomTag::VR_UT:
    case KDicomTag::VR_OF:
        {
            if (isImplicit())
            {
                // Implicit VR with 32-bit length
                if(m_lEndian)
                    len = ((b3<<24) | (b2<<16) | (b1<<8) | b0);
                else
                    len = ((b0<<24) | (b1<<16) | (b2<<8) | b3);
            }
            else
            //if((b2 == 0) && (b3 == 0))
            {
                len = m_pStream->getInt();
                return len;
            }
        }
        break;

    case KDicomTag::VR_AE:
    case KDicomTag::VR_AS:
    case KDicomTag::VR_AT:
    case KDicomTag::VR_CS:
    case KDicomTag::VR_DA:
    case KDicomTag::VR_DS:
    case KDicomTag::VR_DT:
    case KDicomTag::VR_FD:
    case KDicomTag::VR_FL:
    case KDicomTag::VR_IS:
    case KDicomTag::VR_LO:
    case KDicomTag::VR_LT:
    case KDicomTag::VR_PN:
    case KDicomTag::VR_SH:
    case KDicomTag::VR_SL:
    case KDicomTag::VR_SS:
    case KDicomTag::VR_ST:
    case KDicomTag::VR_TM:
    case KDicomTag::VR_UI:
    case KDicomTag::VR_US:
    case KDicomTag::VR_UL:
        if (isImplicit())
        {
            if(m_lEndian)
                len = ((b3<<24) | (b2<<16) | (b1<<8) | b0);
            else
                len = ((b0<<24) | (b1<<16) | (b2<<8) | b3);
        }
        else
        {
            if (m_lEndian)
                len =  ((b3 << 8) | b2);
            else
                len =  ((b2 << 8) | b3);
        }
        break;

    default:
        m_vr = FindVR(m_tag);

        if (VRundef == m_VRstate && m_vr != KDicomTag::VR_UN)
        {
            m_VRstate = VRimplicit;
            //m_vr = KDicomTag::VR_UN;
        }

        if (m_lEndian)
            len = ((b3 << 24) | (b2 << 16) | (b1 << 8) | b0);
        else
            len = ((b0 << 24) | (b1 << 16) | (b2 << 8) | b3);
        break;
    }

    return len;
}

/*
    Find DICOM header
*/
bool KParser::GetHeader()
{
    int skipCount = 128;
    if (m_pStream->getLength() < skipCount)
    {
        return false;
    }
    while (skipCount > 0)
    {
        skipCount -= m_pStream->seek(skipCount);
    }
    std::string sign;
    m_pStream->getString( sign, 4 );
    if (sign.compare("DICM") == 0)
    {
        return true;
    }
    m_pStream->seek(0);
    DWORD dwsign = (DWORD) m_pStream->getInt();
    m_pStream->seek(0);

    return (
        // Group 0008 tag
        0x00000008 == (dwsign & 0xfff0ffff)
        );
}

DWORD KParser::FindVR(DWORD tag)
{
    return KDicomTag::GetVR(tag);
}

DicomTree* KParser::SReport()
{
    DicomTree* report = FindByTag( m_tree, DcmDict::D_CONTENT_SEQUENCE );

    return report;
}

DicomTree* KParser::FindByTag(DicomTree* node, DWORD tag)
{
    if (node == nullptr)
        return nullptr;

    if (node->children().size() > 0)
    {
        std::vector<KTree<KDicomTag>*>::iterator it;
        //for (it = node->children().begin(); it != node->children().end(); it++)
        for (auto it : node->children())
        {
            //DicomTree* ptree = dynamic_cast<DicomTree*>( *it );
            DicomTree* ptree = static_cast<DicomTree*>( it );
            if (ptree) {
                if (!ptree->empty())
                {
                    //std::cout << "          " << std::hex
                    //    << ptree->data().tag()
                    //    << "\n";
                    if (ptree->data().tag() == tag)
                        return ptree;
                }
            }
        }
    }
    return nullptr;
}

DicomTree* KParser::FindTag(DWORD tag)
{
    if (!m_tree)
        return nullptr;

    return FindByTag(m_tree, tag);
}

const char* KParser::GetTagValue(DWORD tag)
{
    DicomTree* tp = FindTag(tag);
    if (tp)
        return tp->data().tagvals();

    return "";
}

int KParser::GetTagValueN(DWORD tag, int defVal)
{
    DicomTree* tp = FindTag(tag);
    if (tp) {
        switch (tp->data().getType())
        {
        case KDicomTag::tag_intv:
        case KDicomTag::tag_shortv:
            return tp->data().tagvali();
        case KDicomTag::tag_uintv:
        case KDicomTag::tag_ushortv:
            return tp->data().tagvaldw();
        default:
            break;
        }
    }
    return defVal;
}

int KParser::GetTagValueI(DWORD tag, DWORD defVal)
{
    DicomTree* tp = FindTag(tag);
    if (!tp)
        return defVal;
    return tp->data().tagvali();
}

DWORD KParser::GetTagValueUI(DWORD tag, DWORD defVal)
{
    DicomTree* tp = FindTag(tag);
    if (!tp)
        return defVal;
    return tp->data().tagvaldw();
}

double KParser::GetTagValueD(DWORD tag)
{
    DicomTree* tp = FindTag(tag);
    if (!tp)
        return DBL_MIN;
    return tp->data().tagvaldb();
}

std::shared_ptr<ImageFrame> KParser::frame(int idx)
{
    if (m_image != nullptr) {
        auto fr = m_image->frame(idx);
        if (fr != nullptr) {
            return (m_image->frame(idx));
        }
    }
    return nullptr;
}

// exposed DICOM image parameters
int KParser::GetWindowC() const noexcept
{
    if (m_image == nullptr) return DcmDict::DefWindowCenter;

    return m_image->getWCenter();
}

int KParser::GetWindowW() const noexcept
{
    if (m_image == nullptr) return DcmDict::DefWindowWidth;

    return m_image->getWWidth();
}

uint32_t KParser::GetPaddingValue() const noexcept
{
    if (m_image == nullptr) return 0;

    return m_image->GetPaddingValue();
}

int KParser::isBWinverted() const noexcept
{
    if (m_image == nullptr) return false;

    return m_image->isBWinverted();
}

