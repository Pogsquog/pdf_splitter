#include "pdf_splitter.hpp"

#include <mupdf/fitz.h>
#include <mupdf/pdf.h>

#include <sstream>
#include <string>

namespace {

class ScopedContext {
public:
    explicit ScopedContext(fz_context* value) : value_(value) {}
    ~ScopedContext() {
        if (value_ != nullptr) {
            fz_drop_context(value_);
        }
    }

    ScopedContext(const ScopedContext&) = delete;
    ScopedContext& operator=(const ScopedContext&) = delete;

    fz_context* get() const { return value_; }

private:
    fz_context* value_;
};

template <typename T, void (*DropFn)(fz_context*, T*)>
class ScopedFz {
public:
    ScopedFz() : ctx_(nullptr), value_(nullptr) {}
    ScopedFz(fz_context* ctx, T* value) : ctx_(ctx), value_(value) {}
    ~ScopedFz() {
        if (value_ != nullptr) {
            DropFn(ctx_, value_);
        }
    }

    ScopedFz(const ScopedFz&) = delete;
    ScopedFz& operator=(const ScopedFz&) = delete;

    ScopedFz(ScopedFz&& other) noexcept : ctx_(other.ctx_), value_(other.value_) {
        other.ctx_ = nullptr;
        other.value_ = nullptr;
    }

    ScopedFz& operator=(ScopedFz&& other) noexcept {
        if (this != &other) {
            if (value_ != nullptr) {
                DropFn(ctx_, value_);
            }
            ctx_ = other.ctx_;
            value_ = other.value_;
            other.ctx_ = nullptr;
            other.value_ = nullptr;
        }
        return *this;
    }

    T* get() const { return value_; }

private:
    fz_context* ctx_;
    T* value_;
};

std::string make_error(const std::string& prefix, const char* detail) {
    std::ostringstream oss;
    oss << prefix;
    if (detail != nullptr && detail[0] != '\0') {
        oss << ": " << detail;
    }
    return oss.str();
}

}  // namespace

namespace pdf_splitter {

int count_pdf_pages(const std::string& input_path, std::string* error) {
    fz_context* fz_ctx = fz_new_context(nullptr, nullptr, FZ_STORE_UNLIMITED);
    if (fz_ctx == nullptr) {
        if (error != nullptr) {
            *error = "Failed to create muPDF context.";
        }
        return -1;
    }

    ScopedContext context(fz_ctx);
    fz_register_document_handlers(fz_ctx);

    int pages = -1;
    fz_document* raw_doc = nullptr;

    fz_try(fz_ctx) {
        raw_doc = fz_open_document(fz_ctx, input_path.c_str());
    }
    fz_catch(fz_ctx) {
        if (error != nullptr) {
            *error = make_error("Failed to open input PDF", fz_caught_message(fz_ctx));
        }
        return -1;
    }

    ScopedFz<fz_document, fz_drop_document> doc(fz_ctx, raw_doc);

    fz_try(fz_ctx) {
        pages = fz_count_pages(fz_ctx, doc.get());
    }
    fz_catch(fz_ctx) {
        if (error != nullptr) {
            *error = make_error("Failed to count pages", fz_caught_message(fz_ctx));
        }
        return -1;
    }

    return pages;
}

SplitResult split_pdf_range(const std::string& input_path,
                            const std::string& output_path,
                            int start_page,
                            int end_page) {
    SplitResult result{false, "Unknown error"};

    fz_context* fz_ctx = fz_new_context(nullptr, nullptr, FZ_STORE_UNLIMITED);
    if (fz_ctx == nullptr) {
        result.error = "Failed to create muPDF context.";
        return result;
    }

    ScopedContext context(fz_ctx);
    fz_register_document_handlers(fz_ctx);

    fz_document* raw_src = nullptr;
    pdf_document* raw_src_pdf = nullptr;
    pdf_document* raw_dst_pdf = nullptr;
    pdf_graft_map* raw_graft = nullptr;

    fz_try(fz_ctx) {
        raw_src = fz_open_document(fz_ctx, input_path.c_str());
    }
    fz_catch(fz_ctx) {
        result.error = make_error("Failed to open input PDF", fz_caught_message(fz_ctx));
        return result;
    }

    ScopedFz<fz_document, fz_drop_document> src_doc(fz_ctx, raw_src);

    fz_try(fz_ctx) {
        raw_src_pdf = pdf_specifics(fz_ctx, src_doc.get());
    }
    fz_catch(fz_ctx) {
        result.error = make_error("Failed to inspect input PDF", fz_caught_message(fz_ctx));
        return result;
    }

    if (raw_src_pdf == nullptr) {
        result.error = "Input is not a PDF document.";
        return result;
    }

    ScopedFz<pdf_document, pdf_drop_document> dst_pdf(fz_ctx, nullptr);
    ScopedFz<pdf_graft_map, pdf_drop_graft_map> graft(fz_ctx, nullptr);

    fz_try(fz_ctx) {
        raw_dst_pdf = pdf_create_document(fz_ctx);
        dst_pdf = ScopedFz<pdf_document, pdf_drop_document>(fz_ctx, raw_dst_pdf);

        raw_graft = pdf_new_graft_map(fz_ctx, raw_dst_pdf);
        graft = ScopedFz<pdf_graft_map, pdf_drop_graft_map>(fz_ctx, raw_graft);

        for (int page = start_page - 1; page <= end_page - 1; ++page) {
            pdf_obj* page_obj = pdf_lookup_page_obj(fz_ctx, raw_src_pdf, page);
            pdf_obj* grafted = pdf_graft_mapped_object(fz_ctx, raw_graft, page_obj);
            ScopedFz<pdf_obj, pdf_drop_obj> grafted_guard(fz_ctx, grafted);
            pdf_insert_page(fz_ctx, raw_dst_pdf, -1, grafted);
        }

        pdf_write_options opts = pdf_default_write_options;
        pdf_save_document(fz_ctx, raw_dst_pdf, output_path.c_str(), &opts);
    }
    fz_catch(fz_ctx) {
        result.error = make_error("Failed to split PDF", fz_caught_message(fz_ctx));
        return result;
    }

    result.ok = true;
    result.error.clear();
    return result;
}

}  // namespace pdf_splitter
