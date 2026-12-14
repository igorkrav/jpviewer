cmake_minimum_required(VERSION 3.15)
project(RJP_Project VERSION 1.0 LANGUAGES CXX)

# Enforce C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# -----------------------------------------------------------------------------
# Find System Dependencies
# -----------------------------------------------------------------------------
set(ENV{PKG_CONFIG_PATH} "/opt/libjpeg-turbo/lib64/pkgconfig:/usr/local/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
find_package(PkgConfig REQUIRED)

# Graphics Libraries
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)
find_path(GLM_INCLUDE_DIR glm/glm.hpp REQUIRED)

# Imaging Libraries (IMPORTED_TARGET automatically provides include & link dirs)
pkg_check_modules(TURBOJPEG REQUIRED IMPORTED_TARGET libturbojpeg>=3.0)
pkg_check_modules(JXL REQUIRED IMPORTED_TARGET libjxl)
pkg_check_modules(JXL_THREADS REQUIRED IMPORTED_TARGET libjxl_threads)

# -----------------------------------------------------------------------------
# 1. Build the Static Library (libdicom.a)
# -----------------------------------------------------------------------------
add_library(dicom STATIC
    DICOM2/ctools.cpp
    DICOM2/DcmDict.cpp
    DICOM2/DicomImage.cpp
    DICOM2/DicomTag.cpp
    DICOM2/DicomTagInit.cpp
    DICOM2/DicomTree.cpp
    DICOM2/Image.cpp
    DICOM2/ImageData.cpp
    DICOM2/ImageFile.cpp
    DICOM2/ImageFrame.cpp
    DICOM2/jpegImage.cpp
    DICOM2/jxlImage.cpp
    DICOM2/LibraryInit.cpp
    DICOM2/memstream.cpp
    DICOM2/Parser.cpp
    DICOM2/StrMap.cpp
    DICOM2/Texture.cpp
    DICOM2/Tree.cpp
    DICOM2/UnitConvert.cpp
)

target_include_directories(dicom PUBLIC DICOM2)
target_compile_options(dicom PRIVATE -Wno-multichar)

target_link_libraries(dicom
    PUBLIC
        PkgConfig::TURBOJPEG
        PkgConfig::JXL
        PkgConfig::JXL_THREADS
)

# -----------------------------------------------------------------------------
# 2. Embed Shader Files via Linker
# -----------------------------------------------------------------------------
add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/fsshader.o"
    COMMAND ${CMAKE_LINKER} -r -z noexecstack -b binary "render.fs" -o "${CMAKE_CURRENT_BINARY_DIR}/fsshader.o"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/readjpg/shaders"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/readjpg/shaders/render.fs"
    COMMENT "Embedding fragment shader into object file"
    VERBATIM
)

add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/vsshader.o"
    COMMAND ${CMAKE_LINKER} -r -z noexecstack -b binary "render.vs" -o "${CMAKE_CURRENT_BINARY_DIR}/vsshader.o"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/readjpg/shaders"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/readjpg/shaders/render.vs"
    COMMENT "Embedding vertex shader into object file"
    VERBATIM
)

# -----------------------------------------------------------------------------
# 3. Define Executable (rjp)
# -----------------------------------------------------------------------------
add_executable(rjp
    readjpg/file_list.cpp
    readjpg/readjpg.cpp
    readjpg/Screen.cpp
    readjpg/ScreenController.cpp
    readjpg/ScreenModel.cpp
    readjpg/ScreenView.cpp
    readjpg/shader.cpp
    readjpg/RjConfig.cpp
    readjpg/FontRenderer.cpp
    readjpg/Matrix2.cpp
    readjpg/Storage.cpp
    readjpg/ZipDir.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/fsshader.o"
    "${CMAKE_CURRENT_BINARY_DIR}/vsshader.o"
)

target_link_libraries(rjp
    PRIVATE
        dicom
        OpenGL::GL
        GLEW::GLEW
        glfw
)

# -----------------------------------------------------------------------------
# 4. Install & CPack Release Packaging (.tar.gz and .deb)
# -----------------------------------------------------------------------------
include(GNUInstallDirs)

# Bundle libturbojpeg 3.x runtime libraries into lib/jpviewer/ and set RPATH
set_target_properties(rjp PROPERTIES
    INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}/jpviewer"
)

file(GLOB TURBOJPEG_RUNTIME_LIBS "/opt/libjpeg-turbo/lib64/libturbojpeg.so*")
if(TURBOJPEG_RUNTIME_LIBS)
    install(FILES ${TURBOJPEG_RUNTIME_LIBS} DESTINATION "${CMAKE_INSTALL_LIBDIR}/jpviewer")
endif()

# Generate standard Linux .desktop entry in the build directory
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/jpviewer.desktop"
"[Desktop Entry]
Type=Application
Name=JPViewer
Comment=High-performance OpenGL image viewer
Exec=rjp %f
Terminal=false
Categories=Graphics;Viewer;
MimeType=image/jpeg;image/jxl;application/dicom;
")

# Install executable, documentation, and desktop entry to standard FHS paths
install(TARGETS rjp DESTINATION "${CMAKE_INSTALL_BINDIR}")

install(FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE.txt"
    "${CMAKE_CURRENT_SOURCE_DIR}/THIRD-PARTY-NOTICES.txt"
    DESTINATION "${CMAKE_INSTALL_DOCDIR}"
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/jpviewer.desktop"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
)

# Generate Debian postinst / postrm hooks with executable permissions (CMake 3.15+ safe)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/tmp/postinst"
"#!/bin/sh
set -e
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database -q /usr/share/applications || true
fi
")

file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/tmp/postrm"
"#!/bin/sh
set -e
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database -q /usr/share/applications || true
fi
")

file(COPY
    "${CMAKE_CURRENT_BINARY_DIR}/tmp/postinst"
    "${CMAKE_CURRENT_BINARY_DIR}/tmp/postrm"
    DESTINATION "${CMAKE_CURRENT_BINARY_DIR}"
    FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
)

# General CPack Metadata
set(CPACK_PACKAGE_NAME "jpviewer")
set(CPACK_PACKAGE_VENDOR "igorkrav")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "High-performance image viewer with OpenGL, TurboJPEG, JPEG XL, and DICOM support")
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH 0)
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE.txt")

# Include architecture in package filename (e.g., jpviewer-1.0.0-Linux-x86_64.deb)
set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION_MAJOR}.${CPACK_PACKAGE_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")

# Generate both .tar.gz and .deb packages
set(CPACK_GENERATOR "TGZ;DEB")

# Debian (.deb) Package Specifics
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "igorkrav")
set(CPACK_DEBIAN_PACKAGE_SECTION "graphics")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# Add this right under set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS_PRIVATE_DIRS
    "${CMAKE_CURRENT_BINARY_DIR}/_CPack_Packages/${CMAKE_SYSTEM_NAME}/DEB/${CPACK_PACKAGE_FILE_NAME}/usr/${CMAKE_INSTALL_LIBDIR}/jpviewer"
    "/opt/libjpeg-turbo/lib64"
)
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA
    "${CMAKE_CURRENT_BINARY_DIR}/postinst;${CMAKE_CURRENT_BINARY_DIR}/postrm"
)

# Must be the very last line so all CPACK_* variables above are captured
include(CPack)
