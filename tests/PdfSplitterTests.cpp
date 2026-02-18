#include <gtest/gtest.h>
#include <filesystem>
#include "../src/PdfSplitter.hpp"

extern "C" {
#include <mupdf/fitz.h>
}

namespace fs = std::filesystem;

class PdfSplitterTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Locate sample.pdf
        if (fs::exists("/app/sample.pdf")) inputPdf = "/app/sample.pdf";
        else if (fs::exists("../../sample.pdf")) inputPdf = "../../sample.pdf";
        else if (fs::exists("../sample.pdf")) inputPdf = "../sample.pdf";
        else inputPdf = "sample.pdf";

        if (fs::exists(inputPdf)) {
            fz_context *ctx = fz_new_context(NULL, NULL, FZ_STORE_UNLIMITED);
            if (ctx) {
                fz_try(ctx) {
                    fz_register_document_handlers(ctx);
                    fz_document *doc = fz_open_document(ctx, inputPdf.c_str());
                    pageCount = fz_count_pages(ctx, doc);
                    fz_drop_document(ctx, doc);
                } fz_catch(ctx) {
                    pageCount = 0;
                }
                fz_drop_context(ctx);
            }
        }
    }

    void TearDown() override {
        if (fs::exists(outputPdf)) {
            fs::remove(outputPdf);
        }
    }

    std::string inputPdf;
    std::string outputPdf = "test_output.pdf";
    int pageCount = 0;
};

TEST_F(PdfSplitterTest, FileExists) {
    ASSERT_TRUE(fs::exists(inputPdf)) << "sample.pdf not found at " << inputPdf;
    ASSERT_GT(pageCount, 0);
}

TEST_F(PdfSplitterTest, SplitSinglePage) {
    if (pageCount < 1) GTEST_SKIP();
    ASSERT_NO_THROW(PdfSplitter::split(inputPdf, outputPdf, 1, 1));
    ASSERT_TRUE(fs::exists(outputPdf));
    
    // Verify output page count is 1
    fz_context *ctx = fz_new_context(NULL, NULL, FZ_STORE_UNLIMITED);
    int outPages = 0;
    if (ctx) {
        fz_try(ctx) {
            fz_register_document_handlers(ctx);
            fz_document *doc = fz_open_document(ctx, outputPdf.c_str());
            outPages = fz_count_pages(ctx, doc);
            fz_drop_document(ctx, doc);
        } fz_catch(ctx) {
            outPages = -1;
        }
        fz_drop_context(ctx);
    }
    ASSERT_EQ(outPages, 1);
}

TEST_F(PdfSplitterTest, SplitRange) {
    if (pageCount < 3) GTEST_SKIP(); // Need at least 3 pages
    ASSERT_NO_THROW(PdfSplitter::split(inputPdf, outputPdf, 1, 3));
    ASSERT_TRUE(fs::exists(outputPdf));
    
    fz_context *ctx = fz_new_context(NULL, NULL, FZ_STORE_UNLIMITED);
    int outPages = 0;
    if (ctx) {
        fz_try(ctx) {
            fz_register_document_handlers(ctx);
            fz_document *doc = fz_open_document(ctx, outputPdf.c_str());
            outPages = fz_count_pages(ctx, doc);
            fz_drop_document(ctx, doc);
        } fz_catch(ctx) {}
        fz_drop_context(ctx);
    }
    ASSERT_EQ(outPages, 3);
}

TEST_F(PdfSplitterTest, InvalidRange) {
     if (pageCount < 1) GTEST_SKIP();
     ASSERT_THROW(PdfSplitter::split(inputPdf, outputPdf, 0, 1), std::runtime_error);
     ASSERT_THROW(PdfSplitter::split(inputPdf, outputPdf, pageCount + 1, pageCount + 2), std::runtime_error);
     ASSERT_THROW(PdfSplitter::split(inputPdf, outputPdf, 2, 1), std::runtime_error);
}
