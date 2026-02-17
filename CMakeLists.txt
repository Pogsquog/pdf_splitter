cmake_minimum_required(VERSION 3.16)
project(pdf_splitter VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(Sanitizers)
include(Coverage)

option(BUILD_TESTS "Build tests" ON)
option(ENABLE_COVERAGE "Enable code coverage" OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(MUPDF REQUIRED mupdf)

find_library(FREETYPE_LIBRARY freetype)
find_library(ZLIB_LIBRARY z)

set(MUPDF_STATIC_LIBS
    /usr/lib/libmupdf.a
    /usr/lib/libmupdf-third.a
)
set(MUPDF_DEP_LIBS
    /usr/lib/x86_64-linux-gnu/libmujs.so.1
    /usr/lib/x86_64-linux-gnu/libgumbo.so.1
    /usr/lib/x86_64-linux-gnu/libopenjp2.so.7
    /usr/lib/x86_64-linux-gnu/libjbig2dec.so.0
    /usr/lib/x86_64-linux-gnu/libjpeg.so.8
    /usr/lib/x86_64-linux-gnu/libharfbuzz.so.0
)

add_library(pdf_splitter_lib
    src/pdf_splitter.cpp
)

target_include_directories(pdf_splitter_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    PRIVATE
        ${MUPDF_INCLUDE_DIRS}
)

target_link_libraries(pdf_splitter_lib
    PRIVATE
        ${MUPDF_STATIC_LIBS}
        ${MUPDF_DEP_LIBS}
        ${FREETYPE_LIBRARY}
        ${ZLIB_LIBRARY}
        m
        pthread
)

add_executable(pdf_splitter src/main.cpp)
target_link_libraries(pdf_splitter PRIVATE pdf_splitter_lib)

target_compile_options(pdf_splitter PRIVATE ${MUPDF_CFLAGS_OTHER})
target_compile_options(pdf_splitter_lib PRIVATE ${MUPDF_CFLAGS_OTHER})

if(ENABLE_COVERAGE)
    enable_coverage(pdf_splitter_lib)
endif()

if(ENABLE_ASAN OR ENABLE_UBSAN OR ENABLE_TSAN)
    enable_sanitizers(pdf_splitter pdf_splitter_lib)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
