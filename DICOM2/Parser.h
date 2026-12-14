#pragma once
#include <string>

#include "Common.h"
#include "DicomTag.h"
#include "DicomTree.h"
#include "DicomInfo.h"
#include <cstdint>
#include <memory>
class KMemstream;
class ImageData;
class ImageFrame;

class KParser
{
public:
    KParser(void) noexcept;
    KParser(const char* fname);
    KParser(PBYTE pBuffer, int length, DWORD vr, bool lEndian, int baseOffset );
    virtual ~KParser(void);

    bool IsReport() const noexcept { return isReport; }
    bool IsWform() const noexcept { return isWform;}
    int  FrameCount() const noexcept { return frameCount; }
    bool IsImage() const noexcept { return (isImage) || frameCount > 0; }
    bool IsMultiFrame() const noexcept { return frameCount > 1; }

    std::shared_ptr<ImageFrame> frame(int idx);
    std::unique_ptr<ImageData>& getImageData() noexcept { return m_image; }

    int     Parse(DicomTree* pNode = nullptr);
    int     ParseImage(DicomTree* pNode = nullptr);

    bool    isRoot() const noexcept { return (0 == m_curLevel); }

    DicomTree* GetTree() noexcept { return m_tree; }
    DicomTree* SReport();
    DicomTree* FindTag(DWORD tag);
    const char* GetTagValue(DWORD tag);
    int         GetTagValueN(DWORD tag, int defVal = 0);
    int         GetTagValueI(DWORD tag, DWORD defVal = INT_MAX);
    DWORD       GetTagValueUI(DWORD tag, DWORD defVal = UINT_MAX);
    double      GetTagValueD(DWORD tag);

    // exposed DICOM image parameters
    int         GetWindowC() const noexcept;
    int         GetWindowW() const noexcept;
    int         isBWinverted() const noexcept;
    uint32_t    GetPaddingValue() const noexcept;

protected:
    bool ReadDcm();
    bool ReadImage();
    bool GetHeader();
    KDicomTag* CreateTag();
    KDicomTag* CreateTag(DWORD tag, DWORD vr, const char* strval, int length);
    //KDicomTag* CreateTag(DWORD tag, DWORD vr, DWORD val, bool isDW);
    //KDicomTag* CreateTag(DWORD tag, DWORD vr, int   val);
    //KDicomTag* CreateTag(DWORD tag, DWORD vr, double val);

    DWORD GetNextTag();
    int  GetTagLength();
    bool ParseTag();
    void GetValue();

    void FillInfo();

    static DicomTree* FindByTag(DicomTree* node, DWORD tag);

    DicomTree* AddTag(KDicomTag* dcmTag);
    PBYTE GetTagBuffer(int length,int& outLength);         // return pointer to tag buffer (without memory allocation)

    const char* GetValueAsStr();
    void ResetValues();
    void Skip(int n);
    DWORD FindVR(DWORD tag);
    bool    isImplicit() const noexcept {
        return (VRimplicit == m_VRstate);
    }

protected:
    enum VRstate
    {
        VRundef,
        VRexplicit,
        VRimplicit
    } m_VRstate;

    // parsing params
    static int m_level;     // recursion level
    int m_curLevel;     // recursion level
    int m_counter;      // tag counter

    DWORD m_tag;
    int   m_elementLength;

    // DICOM file type
    bool isPresentation;
    bool isReport;
    bool isWform;
    bool isImage;
    std::string RescaleType;
    std::string Modality;
    std::string tranf_sntx;
    int         frameCount;
    dcmFileType dcmType;

    // tag values
    std::string m_strValue;
    int    m_intValue;
    DWORD  m_uintValue;
    double m_dblValue;
    PBYTE  m_pBufValue;

    int    m_tagType;
    int    m_baseOffset;

    DicomTree*   m_tree;
    std::unique_ptr<KMemstream> m_pStream;
    std::unique_ptr<ImageData>  m_image;

    bool    m_lEndian;
    PBYTE   m_buffer;
    int     m_vr;
    KDicomTag tag0;
};

