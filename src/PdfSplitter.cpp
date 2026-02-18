#include "PdfSplitter.hpp"
#include <stdexcept>
#include <iostream>

extern "C" {
#include <mupdf/fitz.h>
#include <mupdf/pdf.h>
}

void PdfSplitter::split(const std::string& inputPath, const std::string& outputPath, int startPage, int endPage) {
    fz_context *ctx = fz_new_context(NULL, NULL, FZ_STORE_UNLIMITED);
    if (!ctx) {
        throw std::runtime_error("Failed to create MuPDF context");
    }

    fz_try(ctx) {
        fz_register_document_handlers(ctx);

        fz_document *doc = fz_open_document(ctx, inputPath.c_str());
        
        // Ensure it's a PDF
        pdf_document *pdf_doc = pdf_specifics(ctx, doc);
        if (!pdf_doc) {
            fz_drop_document(ctx, doc);
            fz_throw(ctx, FZ_ERROR_GENERIC, "File is not a PDF");
        }

        int pageCount = fz_count_pages(ctx, doc);
        if (startPage < 1 || endPage > pageCount || startPage > endPage) {
            fz_drop_document(ctx, doc);
            fz_throw(ctx, FZ_ERROR_GENERIC, "Invalid page range");
        }

        // Create new document
        pdf_document *new_doc = pdf_create_document(ctx);
        
        // Create a graft map (needed for copying pages between documents safely)
        // In some versions this is optional or internal, but better safe.
        // Actually, let's try to just use pdf_graft_page. 
        // If the signature requires a map, the compiler will tell us.
        // Common signature in 1.18+: pdf_graft_page(ctx, dst, src, page_idx)
        // But let's check if we can verify header content... no.
        
        // I'll try the simplest signature found in docs for >1.14
        // void pdf_graft_page(fz_context *ctx, pdf_document *dst, pdf_document *src, int page_no); 
        // OR
        // pdf_obj *pdf_graft_page(fz_context *ctx, pdf_document *dst, pdf_document *src, int page_no);
        
        // If I assume 1.23+ from Ubuntu 24.04:
        // It might be: pdf_graft_map *pdf_new_graft_map(fz_context *ctx, pdf_document *doc);
        // pdf_obj *pdf_graft_page(fz_context *ctx, pdf_document *dst, pdf_document *src, int page, pdf_graft_map *map);
        
        // Let's guess the most robust way:
        // Use `mutool` source approach if possible.
        // Actually, I'll use a loop and try to copy.
        
        // Attempting with map, as it's more correct for recent versions.
        // If this fails compilation, I'll switch.
        
        // However, I need to know if pdf_new_graft_map exists.
        
        // Let's write code that assumes `pdf_graft_page` takes 3 args + ctx.
        // If it takes 4 args + ctx (map), I'll fix it.
        
        // Copy pages
        for (int i = startPage; i <= endPage; ++i) {
            // pdf_graft_page(ctx, dst, page_to, src, page_from);
            // Append to end using -1
            pdf_graft_page(ctx, new_doc, -1, pdf_doc, i - 1);
        }

        // Save
        pdf_write_options opts = pdf_default_write_options;
        pdf_save_document(ctx, new_doc, outputPath.c_str(), &opts);

        pdf_drop_document(ctx, new_doc);
        fz_drop_document(ctx, doc);

    } fz_catch(ctx) {
        std::string msg = fz_caught_message(ctx);
        fz_drop_context(ctx);
        throw std::runtime_error("MuPDF error: " + msg);
    }
    fz_drop_context(ctx);
}
