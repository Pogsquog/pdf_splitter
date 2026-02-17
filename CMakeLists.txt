cmake_minimum_required(VERSION 3.16)
project(pdf_splitter VERSION 1.0.0 LANGUAGES CXX)

# C++ Standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build options
option(BUILD_TESTS "Build unit tests" ON)
option(ENABLE_ASAN "Enable Address Sanitizer" OFF)
option(ENABLE_UBSAN "Enable Undefined Behavior Sanitizer" OFF)
option(ENABLE_TSAN "Enable Thread Sanitizer" OFF)
option(ENABLE_COVERAGE "Enable code coverage" OFF)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Sanitizer configuration
set(SANITIZER_FLAGS "")

if(ENABLE_ASAN)
    set(SANITIZER_FLAGS "${SANITIZER_FLAGS} -fsanitize=address -fno-omit-frame-pointer")
    message(STATUS "Address Sanitizer enabled")
endif()

if(ENABLE_UBSAN)
    set(SANITIZER_FLAGS "${SANITIZER_FLAGS} -fsanitize=undefined")
    message(STATUS "Undefined Behavior Sanitizer enabled")
endif()

if(ENABLE_TSAN)
    set(SANITIZER_FLAGS "${SANITIZER_FLAGS} -fsanitize=thread")
    message(STATUS "Thread Sanitizer enabled")
endif()

if(SANITIZER_FLAGS)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${SANITIZER_FLAGS}")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${SANITIZER_FLAGS}")
endif()

# Coverage configuration
if(ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --coverage -fprofile-arcs -ftest-coverage")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
        message(STATUS "Code coverage enabled")
    endif()
endif()

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

# Find MuPDF
# Try to find via pkg-config first, then via CMake config, then manual
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(MUPDF mupdf)
endif()

if(NOT MUPDF_FOUND)
    find_package(mupdf QUIET CONFIG)
endif()

if(NOT MUPDF_FOUND)
    # Fallback: assume system installation with standard paths
    find_path(MUPDF_INCLUDE_DIR 
        NAMES mupdf/pdf.h
        PATHS /usr/include /usr/local/include /opt/local/include
    )
    
    find_library(MUPDF_LIBRARY 
        NAMES mupdf libmupdf
        PATHS /usr/lib /usr/local/lib /opt/local/lib
    )
    
    if(MUPDF_INCLUDE_DIR AND MUPDF_LIBRARY)
        set(MUPDF_FOUND TRUE)
        set(MUPDF_INCLUDE_DIRS ${MUPDF_INCLUDE_DIR})
        set(MUPDF_LIBRARIES ${MUPDF_LIBRARY})
    endif()
endif()

if(NOT MUPDF_FOUND)
    message(FATAL_ERROR 
        "MuPDF not found. Please install MuPDF or set MUPDF_DIR.\n"
        "On Ubuntu/Debian: sudo apt-get install libmupdf-dev\n"
        "On macOS: brew install mupdf\n"
        "Or build from source: https://github.com/ArtifexSoftware/mupdf"
    )
endif()

message(STATUS "MuPDF found: ${MUPDF_LIBRARIES}")
message(STATUS "MuPDF include dirs: ${MUPDF_INCLUDE_DIRS}")

# Main executable
add_executable(pdf_splitter src/pdf_splitter.cpp)
target_include_directories(pdf_splitter PRIVATE ${MUPDF_INCLUDE_DIRS})

# Link MuPDF libraries - need both main and third-party libs
find_library(MUPDF_THIRD_LIBRARY mupdf-third PATHS /usr/lib /usr/local/lib)
if(MUPDF_THIRD_LIBRARY)
    target_link_libraries(pdf_splitter PRIVATE ${MUPDF_LIBRARIES} ${MUPDF_THIRD_LIBRARY})
else()
    target_link_libraries(pdf_splitter PRIVATE ${MUPDF_LIBRARIES})
endif()

# Additional libraries that MuPDF may depend on
find_package(Freetype REQUIRED)
find_package(JPEG)
find_package(PNG)
find_package(ZLIB)
find_package(OpenJPEG)
find_library(JBIG2DEC_LIBRARY jbig2dec)
find_library(HARFBUZZ_LIBRARY harfbuzz)
find_library(FONTCONFIG_LIBRARY fontconfig)
find_library(MUJS_LIBRARY mujs)
find_library(GUMBO_LIBRARY gumbo)
find_library(EXTRACTOR_LIBRARY extractor)
find_library(PTHREAD_LIBRARY pthread)

set(MUPDF_EXTRA_LIBS 
    ${FREETYPE_LIBRARIES}
    ${FREETYPE_LIBRARY}
)

if(JPEG_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${JPEG_LIBRARY})
endif()
if(PNG_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${PNG_LIBRARY})
endif()
if(ZLIB_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${ZLIB_LIBRARY})
endif()
if(OpenJPEG_LIBRARIES)
    list(APPEND MUPDF_EXTRA_LIBS ${OpenJPEG_LIBRARIES})
elseif(OPENJPEG_LIBRARIES)
    list(APPEND MUPDF_EXTRA_LIBS ${OPENJPEG_LIBRARIES})
endif()
if(JBIG2DEC_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${JBIG2DEC_LIBRARY})
endif()
if(HARFBUZZ_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${HARFBUZZ_LIBRARY})
endif()
if(FONTCONFIG_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${FONTCONFIG_LIBRARY})
endif()
if(MUJS_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${MUJS_LIBRARY})
endif()
if(GUMBO_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${GUMBO_LIBRARY})
endif()
if(EXTRACTOR_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${EXTRACTOR_LIBRARY})
endif()
if(PTHREAD_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${PTHREAD_LIBRARY})
endif()

# Also need system libraries
find_library(MATH_LIBRARY m)
if(MATH_LIBRARY)
    list(APPEND MUPDF_EXTRA_LIBS ${MATH_LIBRARY})
endif()

if(MUPDF_EXTRA_LIBS)
    target_link_libraries(pdf_splitter PRIVATE ${MUPDF_EXTRA_LIBS})
endif()

# Install target
install(TARGETS pdf_splitter DESTINATION bin)

# Tests
if(BUILD_TESTS)
    enable_testing()
    
    # Find or download Catch2 for testing
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.0
    )
    FetchContent_MakeAvailable(Catch2)
    
    # Test executable
    add_executable(test_pdf_splitter tests/test_pdf_splitter.cpp)
    target_include_directories(test_pdf_splitter PRIVATE ${MUPDF_INCLUDE_DIRS})
    
    set(TEST_LIBS 
        ${MUPDF_LIBRARIES}
        ${MUPDF_EXTRA_LIBS}
        Catch2::Catch2WithMain
    )
    if(MUPDF_THIRD_LIBRARY)
        list(APPEND TEST_LIBS ${MUPDF_THIRD_LIBRARY})
    endif()
    target_link_libraries(test_pdf_splitter PRIVATE ${TEST_LIBS})
    
    # Register tests
    add_test(NAME pdf_splitter_tests COMMAND test_pdf_splitter)
    
    # Coverage target
    if(ENABLE_COVERAGE)
        find_program(GCOV_PATH gcov)
        find_program(LCOV_PATH lcov)
        find_program(GENHTML_PATH genhtml)
        
        if(LCOV_PATH AND GENHTML_PATH)
            add_custom_target(coverage
                COMMAND ${LCOV_PATH} --directory . --zerocounters
                COMMAND ${CMAKE_BINARY_DIR}/tests/test_pdf_splitter
                COMMAND ${LCOV_PATH} --directory . --capture --output-file coverage.info
                COMMAND ${LCOV_PATH} --remove coverage.info '/usr/*' '*/tests/*' --output-file coverage.info
                COMMAND ${GENHTML_PATH} coverage.info --output-directory coverage_report
                WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
                COMMENT "Generating code coverage report..."
            )
        endif()
    endif()
endif()

# Print configuration summary
message(STATUS "")
message(STATUS "=== PDF Splitter Configuration ===")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Build tests: ${BUILD_TESTS}")
message(STATUS "Address Sanitizer: ${ENABLE_ASAN}")
message(STATUS "Undefined Behavior Sanitizer: ${ENABLE_UBSAN}")
message(STATUS "Thread Sanitizer: ${ENABLE_TSAN}")
message(STATUS "Code Coverage: ${ENABLE_COVERAGE}")
message(STATUS "==================================")
