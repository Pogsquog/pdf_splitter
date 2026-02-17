include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.4
)

FetchContent_MakeAvailable(Catch2)

add_executable(pdf_splitter_tests
    test_main.cpp
    test_pdf_splitter.cpp
)

target_link_libraries(pdf_splitter_tests
    PRIVATE
        pdf_splitter_lib
        Catch2::Catch2WithMain
)

target_include_directories(pdf_splitter_tests
    PRIVATE
        ${MUPDF_INCLUDE_DIRS}
)

if(ENABLE_COVERAGE)
    enable_coverage(pdf_splitter_tests)
endif()

if(ENABLE_ASAN OR ENABLE_UBSAN OR ENABLE_TSAN)
    enable_sanitizers(pdf_splitter_tests)
endif()

add_test(NAME pdf_splitter_tests COMMAND pdf_splitter_tests)

create_coverage_target()
