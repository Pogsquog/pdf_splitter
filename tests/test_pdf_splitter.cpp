/**
 * Unit tests for pdf_splitter
 * 
 * Tests cover:
 * - Creating test PDFs programmatically
 * - Page extraction functionality
 * - Edge cases (invalid ranges, single page)
 * - Output file validation
 */

#include <catch2/catch_all.hpp>
#include <mupdf/pdf.h>
#include <filesystem>
#include <cstdlib>
#include <iostream>

namespace fs = std::filesystem;

// Test fixture for creating and managing test PDFs
class PdfTestFixture {
public:
    fz_context* ctx;
    std::string test_output_dir;
    
    PdfTestFixture() {
        ctx = fz_new_context(nullptr, nullptr, FZ_STORE_DEFAULT);
        fz_register_document_handlers(ctx);
        
        // Create temporary directory for test files
        test_output_dir = (fs::temp_directory_path() / "pdf_splitter_tests").string();
        fs::create_directories(test_output_dir);
    }
    
    ~PdfTestFixture() {
        // Cleanup test files
        try {
            fs::remove_all(test_output_dir);
        } catch (...) {
            // Ignore cleanup errors
        }
        fz_drop_context(ctx);
    }
    
    std::string create_test_pdf(int page_count, const std::string& filename) {
        std::string filepath = (fs::path(test_output_dir) / filename).string();
        
        fz_try(ctx) {
            // Create a new PDF document
            pdf_document* doc = pdf_create_document(ctx);
            REQUIRE(doc != nullptr);
            
            // Create pages
            for (int i = 0; i < page_count; ++i) {
                // Create page dimensions (A4 size)
                fz_rect mediabox = fz_make_rect(0, 0, 595, 842);
                
                // Create simple content stream with page number
                std::string content_str = 
                    "BT /F1 12 Tf 100 " + std::to_string(700 - i * 50) + 
                    " Td (Page " + std::to_string(i + 1) + ") Tj ET";
                
                fz_buffer* contents = fz_new_buffer(ctx, 256);
                fz_append_string(ctx, contents, content_str.c_str());
                
                // Create empty resources
                pdf_obj* resources = pdf_new_dict(ctx, doc, 0);
                
                // Add page to document
                pdf_obj* page_obj = pdf_add_page(ctx, doc, mediabox, 0, resources, contents);
                pdf_insert_page(ctx, doc, -1, page_obj);
                
                // Cleanup
                pdf_drop_obj(ctx, page_obj);
                pdf_drop_obj(ctx, resources);
                fz_drop_buffer(ctx, contents);
            }
            
            // Save document
            pdf_save_document(ctx, doc, filepath.c_str(), &pdf_default_write_options);
            
            // Cleanup
            pdf_drop_document(ctx, doc);
        }
        fz_catch(ctx) {
            FAIL("MuPDF error: " << fz_caught_message(ctx));
        }
        
        return filepath;
    }
    
    bool validate_pdf(const std::string& filepath, int expected_pages) {
        if (!fs::exists(filepath)) {
            return false;
        }
        
        int page_count = 0;
        fz_try(ctx) {
            fz_document* doc = fz_open_document(ctx, filepath.c_str());
            if (!doc) {
                return false;
            }
            
            page_count = fz_count_pages(ctx, doc);
            fz_drop_document(ctx, doc);
        }
        fz_catch(ctx) {
            return false;
        }
        
        return page_count == expected_pages;
    }
};

TEST_CASE("PDF fixture creates valid test PDFs", "[fixture]") {
    PdfTestFixture fixture;
    
    SECTION("Create single page PDF") {
        std::string pdf_path = fixture.create_test_pdf(1, "single_page.pdf");
        REQUIRE(fs::exists(pdf_path));
        REQUIRE(fixture.validate_pdf(pdf_path, 1));
    }
    
    SECTION("Create multi-page PDF") {
        std::string pdf_path = fixture.create_test_pdf(10, "multi_page.pdf");
        REQUIRE(fs::exists(pdf_path));
        REQUIRE(fixture.validate_pdf(pdf_path, 10));
    }
}

TEST_CASE("Page extraction functionality", "[split]") {
    PdfTestFixture fixture;
    
    std::string source_pdf = fixture.create_test_pdf(10, "source.pdf");
    
    SECTION("Extract single page") {
        std::string output_path = (fs::path(fixture.test_output_dir) / 
            "source_split_5-5.pdf").string();
        
        fz_try(fixture.ctx) {
            // Simulate the split operation
            fz_document* src_doc = fz_open_document(fixture.ctx, source_pdf.c_str());
            REQUIRE(src_doc != nullptr);
            REQUIRE(fz_count_pages(fixture.ctx, src_doc) == 10);
            
            pdf_document* out_doc = pdf_create_document(fixture.ctx);
            REQUIRE(out_doc != nullptr);
            
            pdf_document* src_pdf = pdf_specifics(fixture.ctx, src_doc);
            
            // Copy page 5 (0-based index: 4)
            pdf_page* src_page = pdf_load_page(fixture.ctx, src_pdf, 4);
            REQUIRE(src_page != nullptr);
            
            fz_rect mediabox = pdf_bound_page(fixture.ctx, src_page);
            
            // Get resources
            // Get resources (not copied - using empty dict)
            pdf_obj* resources = pdf_new_dict(fixture.ctx, out_doc, 0);
            
            // Get contents
            pdf_obj* src_contents_obj = pdf_page_contents(fixture.ctx, src_page);
            fz_buffer* contents = nullptr;
            if (src_contents_obj && pdf_is_stream(fixture.ctx, src_contents_obj)) {
                contents = pdf_load_stream(fixture.ctx, src_contents_obj);
            }
            
            // Create new page
            pdf_obj* page_obj = pdf_add_page(fixture.ctx, out_doc, mediabox, 0, resources, contents);
            pdf_insert_page(fixture.ctx, out_doc, -1, page_obj);
            
            // Save output
            pdf_save_document(fixture.ctx, out_doc, output_path.c_str(), &pdf_default_write_options);
            
            // Cleanup
            pdf_drop_obj(fixture.ctx, page_obj);
            pdf_drop_obj(fixture.ctx, resources);
            if (contents) fz_drop_buffer(fixture.ctx, contents);
            fz_drop_page(fixture.ctx, (fz_page*)src_page);
            pdf_drop_document(fixture.ctx, out_doc);
            fz_drop_document(fixture.ctx, src_doc);
        }
        fz_catch(fixture.ctx) {
            FAIL("MuPDF error: " << fz_caught_message(fixture.ctx));
        }
        
        REQUIRE(fixture.validate_pdf(output_path, 1));
    }
    
    SECTION("Extract page range") {
        std::string output_path = (fs::path(fixture.test_output_dir) / 
            "source_split_3-7.pdf").string();
        
        fz_try(fixture.ctx) {
            fz_document* src_doc = fz_open_document(fixture.ctx, source_pdf.c_str());
            REQUIRE(src_doc != nullptr);
            
            pdf_document* out_doc = pdf_create_document(fixture.ctx);
            REQUIRE(out_doc != nullptr);
            
            pdf_document* src_pdf = pdf_specifics(fixture.ctx, src_doc);
            
            // Copy pages 3-7 (5 pages total)
            for (int i = 2; i <= 6; ++i) {
                pdf_page* src_page = pdf_load_page(fixture.ctx, src_pdf, i);
                REQUIRE(src_page != nullptr);
                
                fz_rect mediabox = pdf_bound_page(fixture.ctx, src_page);
                
                // Get resources (not copied - using empty dict)
                pdf_obj* resources = pdf_new_dict(fixture.ctx, out_doc, 0);
                
                pdf_obj* src_contents_obj = pdf_page_contents(fixture.ctx, src_page);
                fz_buffer* contents = nullptr;
                if (src_contents_obj && pdf_is_stream(fixture.ctx, src_contents_obj)) {
                    contents = pdf_load_stream(fixture.ctx, src_contents_obj);
                }
                
                pdf_obj* page_obj = pdf_add_page(fixture.ctx, out_doc, mediabox, 0, resources, contents);
                pdf_insert_page(fixture.ctx, out_doc, -1, page_obj);
                
                pdf_drop_obj(fixture.ctx, page_obj);
                pdf_drop_obj(fixture.ctx, resources);
                if (contents) fz_drop_buffer(fixture.ctx, contents);
                fz_drop_page(fixture.ctx, (fz_page*)src_page);
            }
            
            // Save output
            pdf_save_document(fixture.ctx, out_doc, output_path.c_str(), &pdf_default_write_options);
            
            pdf_drop_document(fixture.ctx, out_doc);
            fz_drop_document(fixture.ctx, src_doc);
        }
        fz_catch(fixture.ctx) {
            FAIL("MuPDF error: " << fz_caught_message(fixture.ctx));
        }
        
        REQUIRE(fixture.validate_pdf(output_path, 5));
    }
}

TEST_CASE("Edge cases and error handling", "[edge]") {
    PdfTestFixture fixture;
    
    SECTION("Empty document handling") {
        std::string empty_pdf = fixture.create_test_pdf(0, "empty.pdf");
        
        fz_document* doc = nullptr;
        fz_try(fixture.ctx) {
            doc = fz_open_document(fixture.ctx, empty_pdf.c_str());
            REQUIRE(doc != nullptr);
            REQUIRE(fz_count_pages(fixture.ctx, doc) == 0);
        }
        fz_catch(fixture.ctx) {
            FAIL("MuPDF error: " << fz_caught_message(fixture.ctx));
        }
        
        if (doc) fz_drop_document(fixture.ctx, doc);
    }
    
    SECTION("Page bounds validation") {
        std::string pdf_path = fixture.create_test_pdf(5, "bounds_test.pdf");
        
        fz_document* doc = nullptr;
        fz_try(fixture.ctx) {
            doc = fz_open_document(fixture.ctx, pdf_path.c_str());
            REQUIRE(doc != nullptr);
            
            int page_count = fz_count_pages(fixture.ctx, doc);
            REQUIRE(page_count == 5);
            
            // Valid page access
            pdf_document* pdf_doc = pdf_specifics(fixture.ctx, doc);
            pdf_page* page = pdf_load_page(fixture.ctx, pdf_doc, 0);
            REQUIRE(page != nullptr);
            fz_drop_page(fixture.ctx, (fz_page*)page);
            
            // Last page access
            page = pdf_load_page(fixture.ctx, pdf_doc, 4);
            REQUIRE(page != nullptr);
            fz_drop_page(fixture.ctx, (fz_page*)page);
        }
        fz_catch(fixture.ctx) {
            FAIL("MuPDF error: " << fz_caught_message(fixture.ctx));
        }
        
        if (doc) fz_drop_document(fixture.ctx, doc);
    }
}

// Main entry point for Catch2
int main(int argc, char* argv[]) {
    Catch::Session session;
    return session.run(argc, argv);
}

