include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(pdf_splitter_tests PdfSplitterTests.cpp)
target_link_libraries(pdf_splitter_tests PRIVATE pdf_splitter_lib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(pdf_splitter_tests)
