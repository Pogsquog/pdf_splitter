cmake_minimum_required(VERSION 3.14)
project(pdf_splitter VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_SANITIZERS "Enable sanitizers" OFF)

if(ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(MUPDF REQUIRED mupdf)
# Mupdf static build requires linking dependencies manually if .pc is incomplete
pkg_check_modules(MUPDF_DEPS freetype2 gumbo harfbuzz jbig2dec libjpeg mujs libopenjp2 zlib)

find_library(MUPDF_THIRD_LIB NAMES mupdf-third PATHS ${MUPDF_LIBRARY_DIRS})
if(MUPDF_THIRD_LIB)
    message(STATUS "Found mupdf-third: ${MUPDF_THIRD_LIB}")
    list(APPEND MUPDF_DEPS_LIBRARIES ${MUPDF_THIRD_LIB})
endif()

include_directories(${MUPDF_INCLUDE_DIRS} ${MUPDF_DEPS_INCLUDE_DIRS})
link_directories(${MUPDF_LIBRARY_DIRS} ${MUPDF_DEPS_LIBRARY_DIRS})

add_subdirectory(src)

option(BUILD_TESTING "Build tests" ON)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
