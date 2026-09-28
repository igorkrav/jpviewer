cmake_minimum_required(VERSION 3.15)
project(RJP_Project VERSION 1.0 LANGUAGES CXX)

# Enforce C++17 standard (-std=c++17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# -----------------------------------------------------------------------------
# Find System Dependencies
# -----------------------------------------------------------------------------
find_package(PkgConfig REQUIRED)

# 1. Core Graphics Libraries (-lGL, -lGLEW, -lglfw)
find_package(libjpeg-turbo CONFIG REQUIRED 
    PATHS 
    "/opt/libjpeg-turbo/lib64/cmake/libjpeg-turbo"
    "/opt/libjpeg-turbo/lib/cmake/libjpeg-turbo"
)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED) # System package might use lowercase 'glfw3'

# 2. Imaging Libraries (-lturbojpeg, -ljxl, -ljxl_threads)
#pkg_check_modules(TURBOJPEG REQUIRED IMPORTED_TARGET libturbojpeg)
pkg_check_modules(JXL REQUIRED IMPORTED_TARGET libjxl)
pkg_check_modules(JXL_THREADS REQUIRED IMPORTED_TARGET libjxl_threads)

# -------------------------------------------------------------------
# 1. Build the Static Library (libdicom.a)
# -------------------------------------------------------------------
add_library(dicom STATIC
	DICOM2/ctools.cpp
	DICOM2/DicomTag.cpp
	DICOM2/DicomTagInit.cpp
	DICOM2/DicomTree.cpp
	DICOM2/ImageData.cpp
	DICOM2/ImageFile.cpp
	DICOM2/ImageFrame.cpp
	DICOM2/memstream.cpp
	DICOM2/Parser.cpp
	DICOM2/stdTools.cpp
	DICOM2/StrMap.cpp
	DICOM2/Tree.cpp
	DICOM2/UnitConvert.cpp
)

# -----------------------------------------------------------------------------
# Define Executable and Source Files
# -----------------------------------------------------------------------------
# Maps your input source files to the output binary target named 'rjp' (-o rjp)
add_executable(rjp
	readjpg/DICOMfile.cpp
	readjpg/file_list.cpp
	readjpg/jpegImage.cpp
	readjpg/readjpg.cpp
	readjpg/Screen.cpp
	readjpg/ScreenController.cpp
	readjpg/ScreenModel.cpp
	readjpg/ScreenView.cpp
	readjpg/shader.cpp
	readjpg/strconv.cpp
	readjpg/Texture.cpp
	readjpg/tomlx.cpp
)

# Tell the compiler where to find headers for this library
target_include_directories(dicom PUBLIC DICOM2)
target_include_directories(dicom BEFORE PRIVATE "/opt/libjpeg-turbo/include")
target_include_directories(rjp BEFORE PRIVATE "/opt/libjpeg-turbo/include")

target_link_directories(rjp PRIVATE 
    "/opt/libjpeg-turbo/lib64"
    "/opt/libjpeg-turbo/lib"
)

# -----------------------------------------------------------------------------
# Link Libraries to the Target
# -----------------------------------------------------------------------------
target_link_libraries(rjp
    PRIVATE
		libjpeg-turbo::turbojpeg
        # Graphics
        OpenGL::GL
        GLEW::GLEW
        glfw
        # Imaging
        #PkgConfig::TURBOJPEG
        PkgConfig::JXL
        PkgConfig::JXL_THREADS
		#DICOM
		dicom
)
