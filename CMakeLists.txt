cmake_minimum_required(VERSION 3.16)
project(pdf_splitter VERSION 0.1.0 LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PDF_SPLIT_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(PDF_SPLIT_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(PDF_SPLIT_ENABLE_TSAN "Enable ThreadSanitizer" OFF)
option(PDF_SPLIT_ENABLE_COVERAGE "Enable coverage flags" OFF)

if(PDF_SPLIT_ENABLE_TSAN AND PDF_SPLIT_ENABLE_ASAN)
  message(FATAL_ERROR "TSAN and ASAN cannot be enabled together")
endif()

set(PDF_SPLIT_COMMON_COMPILE_FLAGS "")
set(PDF_SPLIT_COMMON_LINK_FLAGS "")

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  if(PDF_SPLIT_ENABLE_ASAN)
    list(APPEND PDF_SPLIT_COMMON_COMPILE_FLAGS -fsanitize=address -fno-omit-frame-pointer)
    list(APPEND PDF_SPLIT_COMMON_LINK_FLAGS -fsanitize=address)
  endif()

  if(PDF_SPLIT_ENABLE_UBSAN)
    list(APPEND PDF_SPLIT_COMMON_COMPILE_FLAGS -fsanitize=undefined)
    list(APPEND PDF_SPLIT_COMMON_LINK_FLAGS -fsanitize=undefined)
  endif()

  if(PDF_SPLIT_ENABLE_TSAN)
    list(APPEND PDF_SPLIT_COMMON_COMPILE_FLAGS -fsanitize=thread)
    list(APPEND PDF_SPLIT_COMMON_LINK_FLAGS -fsanitize=thread)
  endif()

  if(PDF_SPLIT_ENABLE_COVERAGE)
    list(APPEND PDF_SPLIT_COMMON_COMPILE_FLAGS --coverage -O0 -g)
    list(APPEND PDF_SPLIT_COMMON_LINK_FLAGS --coverage)
  endif()
endif()

function(pdf_splitter_apply_target_flags target_name)
  if(PDF_SPLIT_COMMON_COMPILE_FLAGS)
    target_compile_options(${target_name} PRIVATE ${PDF_SPLIT_COMMON_COMPILE_FLAGS})
  endif()
  if(PDF_SPLIT_COMMON_LINK_FLAGS)
    target_link_options(${target_name} PRIVATE ${PDF_SPLIT_COMMON_LINK_FLAGS})
  endif()
endfunction()

add_library(pdf_splitter_lib src/pdf_splitter.cpp src/cli.cpp)
target_include_directories(pdf_splitter_lib PUBLIC include)

find_package(PkgConfig REQUIRED)

execute_process(
  COMMAND pkg-config --cflags mupdf
  RESULT_VARIABLE MUPDF_CFLAGS_RESULT
  OUTPUT_VARIABLE MUPDF_CFLAGS_OUTPUT
  OUTPUT_STRIP_TRAILING_WHITESPACE
)

execute_process(
  COMMAND pkg-config --libs --static mupdf
  RESULT_VARIABLE MUPDF_LIBS_RESULT
  OUTPUT_VARIABLE MUPDF_LIBS_OUTPUT
  OUTPUT_STRIP_TRAILING_WHITESPACE
)

execute_process(
  COMMAND pkg-config --libs --static harfbuzz
  RESULT_VARIABLE HARFBUZZ_LIBS_RESULT
  OUTPUT_VARIABLE HARFBUZZ_LIBS_OUTPUT
  OUTPUT_STRIP_TRAILING_WHITESPACE
)

if(NOT MUPDF_CFLAGS_RESULT EQUAL 0 OR NOT MUPDF_LIBS_RESULT EQUAL 0)
  message(FATAL_ERROR "Failed to resolve muPDF via pkg-config. Install libmupdf-dev and private deps.")
endif()

separate_arguments(MUPDF_CFLAGS_LIST UNIX_COMMAND "${MUPDF_CFLAGS_OUTPUT}")
separate_arguments(MUPDF_LIBS_LIST UNIX_COMMAND "${MUPDF_LIBS_OUTPUT}")

target_compile_options(pdf_splitter_lib PRIVATE ${MUPDF_CFLAGS_LIST})
target_link_libraries(pdf_splitter_lib PRIVATE ${MUPDF_LIBS_LIST})

if(HARFBUZZ_LIBS_RESULT EQUAL 0)
  separate_arguments(HARFBUZZ_LIBS_LIST UNIX_COMMAND "${HARFBUZZ_LIBS_OUTPUT}")
  target_link_libraries(pdf_splitter_lib PRIVATE ${HARFBUZZ_LIBS_LIST})
endif()

add_executable(pdf_split src/main.cpp)
target_link_libraries(pdf_split PRIVATE pdf_splitter_lib)

target_compile_options(pdf_splitter_lib PRIVATE -Wall -Wextra -Wpedantic)
target_compile_options(pdf_split PRIVATE -Wall -Wextra -Wpedantic)
pdf_splitter_apply_target_flags(pdf_splitter_lib)
pdf_splitter_apply_target_flags(pdf_split)

if(BUILD_TESTING)
  add_executable(test_cli tests/test_cli.cpp)
  target_link_libraries(test_cli PRIVATE pdf_splitter_lib)
  pdf_splitter_apply_target_flags(test_cli)
  add_test(NAME test_cli COMMAND test_cli)

  add_executable(test_pdf_splitter tests/test_pdf_splitter.cpp)
  target_link_libraries(test_pdf_splitter PRIVATE pdf_splitter_lib)
  target_compile_definitions(test_pdf_splitter PRIVATE PDF_SPLITTER_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  pdf_splitter_apply_target_flags(test_pdf_splitter)
  if(PDF_SPLIT_ENABLE_TSAN)
    message(STATUS "Skipping test_pdf_splitter under TSAN due static muPDF runtime incompatibility.")
  else()
    add_test(NAME test_pdf_splitter COMMAND test_pdf_splitter)
  endif()
endif()
