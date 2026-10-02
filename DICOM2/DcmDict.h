#pragma once

// SR related codes
// 0040:A043 - 0008:0100 values
#define code_Findings                               "121070"
#define code_FindSite                               "G-C0E3"

// D_RELATIONSHIP_TYPE definitions
#define D_RELATIONSHIP_TYPE_HAS_CONCEPT_MOD         "HAS CONCEPT MOD"
#define D_RELATIONSHIP_TYPE_CONTAINS                "CONTAINS"
#define D_RELATIONSHIP_TYPE_HAS_OBS_CONTEXT         "HAS OBS CONTEXT"
#define D_RELATIONSHIP_TYPE_HAS_ACQ_CONTEXT         "HAS ACQ CONTEXT"

// D_VALUE_TYPE
#define D_VALUE_TYPE_CODE                           "CODE"
#define D_VALUE_TYPE_CONTAINER                      "CONTAINER"
#define D_VALUE_TYPE_NUM                            "NUM"
#define D_VALUE_TYPE_TEXT                           "TEXT"

#define D_PATIENT_CHARACTERISTICS_CODE              "121118"
#define D_PATIENT_CHARACTERISTICS                   "Patient Characteristics"

#define D_FINDING_SITE_CODE                         "G-C0E3"
#define D_FINDING_SITE                              "Finding Site"

#define D_IMAGE_MODE_CODE                           "G-0373"
#define D_IMAGE_MODE                                "Image Mode"

#define D_CARDIAC_CYCLE_POINT_CODE                  "R-4089A"
#define D_CARDIAC_CYCLE_POINT                       "Cardiac Cycle Point"

#define D_MEASUREMENT_METHOD_CODE                   "G-C036"
#define D_MEASUREMENT_METHOD                        "Measurement Method"

#define D_IMAGE_VIEW_CODE                           "111031"
#define D_IMAGE_VIEW                                "Image View"

#define D_FLOW_DIRECTION_CODE                       "G-C048"
#define D_FLOW_DIRECTION                            "Flow Direction"

#define D_DERIVATION_CODE                           "121401"
#define D_DERIVATION                                "Derivation"

// Photometric Interpretation definitions
constexpr char* PHOTO_INTR_MONOCHROME1     = "MONOCHROME1";
constexpr char* PHOTO_INTR_MONOCHROME2     = "MONOCHROME2";
constexpr char* PHOTO_INTR_YBR_RCT         = "YBR_RCT";
constexpr char* PHOTO_INTR_YBR_ICT         = "YBR_ICT";
constexpr char* PHOTO_INTR_YBR_PARTIAL_420 = "YBR_PARTIAL_420";
constexpr char* PHOTO_INTR_YBR_FULL_422    = "YBR_FULL_422";
constexpr char* PHOTO_INTR_PALETTE_COLOR   = "PALETTE COLOR";
constexpr char* PHOTO_INTR_RGB             = "RGB";
// 
//constexpr char* PHOTO_INTR_ = "";

class DcmDict
{
public:
    static const uint32_t DefWindowCenter = 127;
    static const uint32_t DefWindowWidth  = 256;

    enum Dict
    {
       D_PATIENT_NAME                      = 0x00100010,

       TRANSFER_SYNTAX                     = 0x00020010,

       // 0008
       D_STUDY_DATE                        = 0x00080020,
       D_MODALITY                          = 0x00080060,
       D_MANUFACTURER                      = 0x00080070,

       D_CODE_VALUE                        = 0x00080100,
       D_CODING_SCHEME_DESIGNATOR          = 0x00080102,
       D_CODING_SCHEME_VERSION             = 0x00080103,
       D_CODE_MEANING                      = 0x00080104,

       // 0010
       D_BIRTH_DATE                        = 0x00100030,
       D_GENDER                            = 0x00100040,
       D_AGE                               = 0x00101010,
       D_PATIENTS_HEIGHT                   = 0x00101020,
       D_PATIENTS_WEIGHT                   = 0x00101030,

       // 0018
       D_HEART_RATE                        = 0x00181088,

       // 0040
       D_MEASURED_VALUE_SEQUENCE           = 0x0040a300,

       D_RELATIONSHIP_TYPE                 = 0x0040A010,
       D_VALUE_TYPE                        = 0x0040A040,
       D_CONCEPT_NAME_CODE_SEQUENCE        = 0x0040A043,

       D_CONCEPT_CODE_SEQUENCE             = 0x0040A168,

       D_NUMERIC_VALUE                     = 0x0040a30a,
       D_WAVEFORM_ANNOTATION_SEQUENCE      = 0x0040b020,
       D_MEASUREMENT_UNITS_CODE_SEQUENC    = 0x004008ea,

       D_CONTENT_SEQUENCE                  = 0x0040a730,

       // 0070
       D_UNFORMATTED_TEXT_VALUE            = 0x00700006,

       // buffers
       D_PIXEL_DATA                        = 0x7FE00010,

       D_SQ00                              = 0xfffee000,
       D_SQdd                              = 0xfffee0dd,
       D_SQ0d                              = 0xfffee00d,

    };
};