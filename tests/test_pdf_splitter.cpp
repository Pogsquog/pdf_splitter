#include "pdf_splitter.hpp"

#include <filesystem>
#include <iostream>
#include <string>

#ifndef PDF_SPLITTER_SOURCE_DIR
#error "PDF_SPLITTER_SOURCE_DIR is required"
#endif

namespace {

int failures = 0;

void expect_true(bool value, const std::string& message) {
    if (!value) {
        std::cerr << "FAIL: " << message << "\n";
        ++failures;
    }
}

std::filesystem::path sample_pdf() {
    return std::filesystem::path(PDF_SPLITTER_SOURCE_DIR) / "sample.pdf";
}

void test_page_count() {
    std::string error;
    int pages = pdf_splitter::count_pdf_pages(sample_pdf().string(), &error);
    expect_true(pages == 21, "sample.pdf should have 21 pages");
}

void test_split_success() {
    std::filesystem::path output = std::filesystem::temp_directory_path() / "sample_6_8_test.pdf";
    std::error_code ec;
    std::filesystem::remove(output, ec);

    pdf_splitter::SplitResult result =
        pdf_splitter::split_pdf_range(sample_pdf().string(), output.string(), 6, 8);
    expect_true(result.ok, "split should succeed");

    std::string error;
    int pages = pdf_splitter::count_pdf_pages(output.string(), &error);
    expect_true(pages == 3, "split output should contain 3 pages");

    std::filesystem::remove(output, ec);
}

void test_split_failure_for_missing_file() {
    pdf_splitter::SplitResult result =
        pdf_splitter::split_pdf_range("does-not-exist.pdf", "out.pdf", 1, 2);
    expect_true(!result.ok, "missing input should fail");
}

}  // namespace

int main() {
    test_page_count();
    test_split_success();
    test_split_failure_for_missing_file();

    if (failures != 0) {
        return 1;
    }
    return 0;
}
