#include <catch2/catch_test_macros.hpp>
#include "pdf_splitter.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace fs = std::filesystem;

static std::string get_fixtures_dir() {
    return fs::path(__FILE__).parent_path() / "fixtures";
}

static void create_test_pdf(const std::string& path, int num_pages) {
    std::ofstream file(path, std::ios::binary);
    
    std::ostringstream content;
    content << "%PDF-1.4\n";
    content << "%\xe2\xe3\xcf\xd3\n";
    
    std::vector<size_t> offsets;
    
    offsets.push_back(content.tellp());
    content << "1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n";
    
    offsets.push_back(content.tellp());
    content << "2 0 obj\n<< /Type /Pages /Kids [ ";
    for (int i = 0; i < num_pages; ++i) {
        content << (3 + i) << " 0 R ";
    }
    content << "] /Count " << num_pages << " >>\nendobj\n";
    
    for (int i = 0; i < num_pages; ++i) {
        offsets.push_back(content.tellp());
        content << (3 + i) << " 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] >>\nendobj\n";
    }
    
    size_t xref_offset = content.tellp();
    content << "xref\n0 " << (3 + num_pages) << "\n";
    content << "0000000000 65535 f \n";
    for (size_t offset : offsets) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%010zu 00000 n \n", offset);
        content << buf;
    }
    content << "trailer\n<< /Size " << (3 + num_pages) << " /Root 1 0 R >>\n";
    content << "startxref\n" << xref_offset << "\n%%EOF\n";
    
    file << content.str();
}

TEST_CASE("PdfSplitter::split basic functionality", "[pdf_splitter]") {
    PdfSplitter splitter;

    SECTION("splits single page from document") {
        std::string input = get_fixtures_dir() + "/test_single.pdf";
        create_test_pdf(input, 1);

        auto result = splitter.split(input, 0, 0);
        REQUIRE(result.pages_extracted == 1);
        REQUIRE(fs::exists(result.output_path));

        fs::remove(input);
        fs::remove(result.output_path);
    }

    SECTION("splits page range from document") {
        std::string input = get_fixtures_dir() + "/test_range.pdf";
        create_test_pdf(input, 10);

        auto result = splitter.split(input, 6, 8);
        REQUIRE(result.pages_extracted == 3);
        REQUIRE(fs::exists(result.output_path));

        fs::remove(input);
        fs::remove(result.output_path);
    }
}

TEST_CASE("PdfSplitter::split error handling", "[pdf_splitter]") {
    PdfSplitter splitter;

    SECTION("throws on non-existent file") {
        REQUIRE_THROWS_AS(splitter.split("/nonexistent.pdf", 0, 1), PdfSplitter::Error);
    }

    SECTION("throws on invalid page range - start > end") {
        std::string input = get_fixtures_dir() + "/test_invalid.pdf";
        create_test_pdf(input, 5);

        REQUIRE_THROWS_AS(splitter.split(input, 3, 1), PdfSplitter::Error);

        fs::remove(input);
    }

    SECTION("throws on page range exceeding document") {
        std::string input = get_fixtures_dir() + "/test_exceed.pdf";
        create_test_pdf(input, 3);

        REQUIRE_THROWS_AS(splitter.split(input, 0, 10), PdfSplitter::Error);

        fs::remove(input);
    }
}

TEST_CASE("PdfSplitter output path generation", "[pdf_splitter]") {
    PdfSplitter splitter;

    SECTION("generates correct output path") {
        std::string input = get_fixtures_dir() + "/document.pdf";
        create_test_pdf(input, 5);

        auto result = splitter.split(input, 1, 3);
        REQUIRE(result.output_path.find("document_split_1-3.pdf") != std::string::npos);

        fs::remove(input);
        fs::remove(result.output_path);
    }

    SECTION("accepts custom output path") {
        std::string input = get_fixtures_dir() + "/custom_input.pdf";
        std::string output = get_fixtures_dir() + "/custom_output.pdf";
        create_test_pdf(input, 3);

        auto result = splitter.split(input, output, 0, 2);
        REQUIRE(result.output_path == output);
        REQUIRE(fs::exists(output));

        fs::remove(input);
        fs::remove(output);
    }
}
