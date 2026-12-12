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
#find_package(libjpeg-turbo CONFIG REQUIRED 
#    PATHS 
#    "/opt/libjpeg-turbo/lib64/cmake/libjpeg-turbo"
#    "/opt/libjpeg-turbo/lib/cmake/libjpeg-turbo"
#)

# Tell pkg-config where to look for your custom libjpeg-turbo 3.x build
set(ENV{PKG_CONFIG_PATH} "/opt/libjpeg-turbo/lib64/pkgconfig:/usr/local/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")

find_package(PkgConfig REQUIRED)
pkg_check_modules(TURBOJPEG REQUIRED IMPORTED_TARGET libturbojpeg>=3.0)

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

# -----------------------------------------------------------------------------
# Custom Command to Embed Resource File via Linker
# -----------------------------------------------------------------------------
add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/fsshader.o"
    COMMAND ld -r -b binary "render.fs" -o "${CMAKE_CURRENT_BINARY_DIR}/fsshader.o"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/readjpg/shaders"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/readjpg/shaders/render.fs"
    COMMENT "Embedding fragment shader into object file"
    VERBATIM
)
add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/vsshader.o"
    COMMAND ld -r -b binary "render.vs" -o "${CMAKE_CURRENT_BINARY_DIR}/vsshader.o"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/readjpg/shaders"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/readjpg/shaders/render.vs"
    COMMENT "Embedding fragment shader into object file"
    VERBATIM
)

# -----------------------------------------------------------------------------
# Define Executable and Source Files
# -----------------------------------------------------------------------------
# Added "${CMAKE_CURRENT_BINARY_DIR}/fsshader.o" to compile it straight into the rjp binary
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

# Tell the compiler where to find headers for this library
target_include_directories(dicom PUBLIC DICOM2)
target_include_directories(dicom BEFORE PRIVATE "/opt/libjpeg-turbo/include")
target_link_libraries(dicom PUBLIC PkgConfig::TURBOJPEG)

target_include_directories(rjp BEFORE PRIVATE "/opt/libjpeg-turbo/include")

target_link_directories(rjp PRIVATE 
    "/opt/libjpeg-turbo/lib64"
    "/opt/libjpeg-turbo/lib"
)

target_compile_options(dicom PRIVATE -Wno-multichar)

target_link_directories(dicom PRIVATE 
    "/opt/libjpeg-turbo/lib64"
    "/opt/libjpeg-turbo/lib"
)

# -----------------------------------------------------------------------------
# Link Libraries to the Target
# -----------------------------------------------------------------------------
target_link_libraries(rjp
    PRIVATE
        #libjpeg-turbo::turbojpeg
        # Graphics
        OpenGL::GL
        GLEW::GLEW
        glfw
        # Imaging
        PkgConfig::TURBOJPEG
        PkgConfig::JXL
        PkgConfig::JXL_THREADS
		#DICOM
		dicom
)
