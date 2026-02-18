#include "cli.hpp"

#include <iostream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void expect_true(bool value, const std::string& message) {
    if (!value) {
        std::cerr << "FAIL: " << message << "\n";
        ++failures;
    }
}

void test_valid_parse() {
    const char* argv[] = {"pdf_split", "sample.pdf", "6", "8"};
    cli::ParsedArgs out;
    std::string error;
    bool ok = cli::parse_args(4, const_cast<char**>(argv), &out, &error);
    expect_true(ok, "valid parse should succeed");
    expect_true(out.start_page == 6, "start page parsed");
    expect_true(out.end_page == 8, "end page parsed");
    expect_true(out.output_pdf.find("sample_6_8.pdf") != std::string::npos,
                "default output naming");
}

void test_invalid_parse() {
    {
        const char* argv[] = {"pdf_split", "sample.pdf", "a", "8"};
        cli::ParsedArgs out;
        std::string error;
        bool ok = cli::parse_args(4, const_cast<char**>(argv), &out, &error);
        expect_true(!ok, "non-integer start fails");
    }

    {
        const char* argv[] = {"pdf_split", "sample.pdf", "8", "6"};
        cli::ParsedArgs out;
        std::string error;
        bool ok = cli::parse_args(4, const_cast<char**>(argv), &out, &error);
        expect_true(!ok, "end before start fails");
    }

    {
        const char* argv[] = {"pdf_split", "sample.pdf", "0", "6"};
        cli::ParsedArgs out;
        std::string error;
        bool ok = cli::parse_args(4, const_cast<char**>(argv), &out, &error);
        expect_true(!ok, "zero page fails");
    }
}

}  // namespace

int main() {
    test_valid_parse();
    test_invalid_parse();

    if (failures != 0) {
        return 1;
    }
    return 0;
}
