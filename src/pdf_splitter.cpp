#include "pdf_splitter.hpp"
#include <mupdf/fitz.h>
#include <mupdf/pdf.h>
#include <filesystem>
#include <sstream>

PdfSplitter::Result PdfSplitter::split(const std::string& input_path, int start_page, int end_page) {
    std::string output_path = generate_output_path(input_path, start_page, end_page);
    return split(input_path, output_path, start_page, end_page);
}

PdfSplitter::Result PdfSplitter::split(const std::string& input_path, const std::string& output_path, int start_page, int end_page) {
    Result result;
    result.output_path = output_path;
    result.pages_extracted = 0;

    fz_context* ctx = fz_new_context(nullptr, nullptr, FZ_STORE_UNLIMITED);
    if (!ctx) {
        throw Error("Failed to create MuPDF context");
    }

    pdf_document* src_pdf = nullptr;
    pdf_document* dst_pdf = nullptr;

    fz_var(src_pdf);
    fz_var(dst_pdf);

    fz_try(ctx) {
        fz_register_document_handlers(ctx);
        
        src_pdf = pdf_open_document(ctx, input_path.c_str());
        if (!src_pdf) {
            fz_throw(ctx, FZ_ERROR_GENERIC, "Cannot open PDF document");
        }

        int total_pages = pdf_count_pages(ctx, src_pdf);
        validate_page_range(total_pages, start_page, end_page);

        dst_pdf = pdf_create_document(ctx);
        result.pages_extracted = end_page - start_page + 1;

        for (int page_num = start_page; page_num <= end_page; ++page_num) {
            pdf_graft_page(ctx, dst_pdf, page_num - start_page, src_pdf, page_num);
        }

        pdf_write_options opts = { 0 };
        opts.do_compress = 1;
        pdf_save_document(ctx, dst_pdf, output_path.c_str(), &opts);
    }
    fz_catch(ctx) {
        std::string error_msg = fz_caught_message(ctx);
        
        if (src_pdf) pdf_drop_document(ctx, src_pdf);
        if (dst_pdf) pdf_drop_document(ctx, dst_pdf);
        fz_drop_context(ctx);

        std::ostringstream oss;
        oss << "Failed to split PDF: " << error_msg;
        throw Error(oss.str());
    }

    pdf_drop_document(ctx, src_pdf);
    pdf_drop_document(ctx, dst_pdf);
    fz_drop_context(ctx);

    return result;
}

std::string PdfSplitter::generate_output_path(const std::string& input_path, int start_page, int end_page) {
    std::filesystem::path p(input_path);
    std::string stem = p.stem().string();
    std::string ext = p.extension().string();
    std::filesystem::path parent = p.parent_path();

    std::ostringstream oss;
    oss << stem << "_split_" << start_page << "-" << end_page << ext;

    if (parent.empty()) {
        return oss.str();
    }
    return (parent / oss.str()).string();
}

void PdfSplitter::validate_page_range(int total_pages, int start_page, int end_page) {
    if (start_page < 0 || end_page < 0) {
        throw Error("Page numbers must be non-negative");
    }
    if (start_page > end_page) {
        throw Error("Start page cannot be greater than end page");
    }
    if (start_page >= total_pages || end_page >= total_pages) {
        std::ostringstream oss;
        oss << "Page range " << start_page << "-" << end_page
            << " exceeds document length (" << total_pages << " pages)";
        throw Error(oss.str());
    }
}
