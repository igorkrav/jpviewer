# cmake/GenerateThirdPartyNotices.cmake

if(NOT DEFINED OUTPUT_FILE)
    message(FATAL_ERROR "OUTPUT_FILE must be specified")
endif()

file(WRITE "${OUTPUT_FILE}"
"================================================================================
THIRD-PARTY SOFTWARE NOTICES AND INFORMATION
================================================================================

This software incorporates components from the third-party libraries listed
below. The original copyright notices and license terms are provided below.
")

foreach(ENTRY IN LISTS ENTRIES)
    string(REPLACE "|" ";" PARTS "${ENTRY}")
    list(GET PARTS 0 LIB_NAME)
    list(GET PARTS 1 LICENSE_PATH)

    if(EXISTS "${LICENSE_PATH}")
        # If pointing to a C/C++ header, extract only the top license comment block
        if("${LICENSE_PATH}" MATCHES "\\.(h|hpp)$")
            file(STRINGS "${LICENSE_PATH}" HEADER_LINES LIMIT_COUNT 120)
            set(LICENSE_CONTENT "")
            foreach(LINE IN LISTS HEADER_LINES)
                # Stop once preprocessor directives or code begin
                if("${LINE}" MATCHES "^#(ifndef|define|pragma|include)")
                    break()
                endif()
                string(APPEND LICENSE_CONTENT "${LINE}\n")
            endforeach()
        else()
            file(READ "${LICENSE_PATH}" LICENSE_CONTENT)
        endif()

        file(APPEND "${OUTPUT_FILE}"
"\n--------------------------------------------------------------------------------
${LIB_NAME}
--------------------------------------------------------------------------------
${LICENSE_CONTENT}\n")
    else()
        message(WARNING "License file not found for ${LIB_NAME} (${LICENSE_PATH})")
    endif()
endforeach()
