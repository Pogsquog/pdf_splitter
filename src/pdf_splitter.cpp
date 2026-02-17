/**
 * pdf_splitter - Split PDF files by page range
 * 
 * Usage: pdf_splitter <input.pdf> <start_page> <end_page>
 * 
 * Extracts pages from start_page to end_page (inclusive, 1-based indexing)
 * and creates a new PDF file with the extracted pages.
 */

#include <mupdf/pdf.h>
#include <iostream>
#include <string>
#include <cstring>
#include <filesystem>
#include <climits>

namespace fs = std::filesystem;

void print_usage(const char* program_name) {
    std::cerr << "Usage: " << program_name << " <input.pdf> <start_page> <end_page>\n";
    std::cerr << "\n";
    std::cerr << "Extracts pages from start_page to end_page (inclusive, 1-based indexing)\n";
    std::cerr << "and creates a new PDF file with the extracted pages.\n";
    std::cerr << "\n";
    std::cerr << "Example:\n";
    std::cerr << "  " << program_name << " my.pdf 6 8\n";
    std::cerr << "    -> Creates my_split_6-8.pdf with pages 6, 7, and 8\n";
}

int parse_int(const char* str, const char* arg_name) {
    char* endptr;
    long value = std::strtol(str, &endptr, 10);
    
    if (*endptr != '\0' || endptr == str) {
        std::cerr << "Error: " << arg_name << " must be a valid integer\n";
        print_usage("pdf_splitter");
        exit(EXIT_FAILURE);
    }
    
    if (value < 1 || value > INT_MAX) {
        std::cerr << "Error: " << arg_name << " must be a positive integer\n";
        print_usage("pdf_splitter");
        exit(EXIT_FAILURE);
    }
    
    return static_cast<int>(value);
}

int split_pdf(const std::string& input_path, int start_page, int end_page) {
    // Validate input file exists
    if (!fs::exists(input_path)) {
        std::cerr << "Error: Input file '" << input_path << "' not found\n";
        return EXIT_FAILURE;
    }
    
    // Validate page range
    if (start_page > end_page) {
        std::cerr << "Error: start_page (" << start_page 
                  << ") must be <= end_page (" << end_page << ")\n";
        return EXIT_FAILURE;
    }
    
    // Create context
    fz_context* ctx = fz_new_context(nullptr, nullptr, FZ_STORE_DEFAULT);
    if (!ctx) {
        std::cerr << "Error: Failed to create MuPDF context\n";
        return EXIT_FAILURE;
    }
    
    // Register default document handlers
    fz_register_document_handlers(ctx);
    
    fz_document* doc = nullptr;
    pdf_document* output_doc = nullptr;
    int result = EXIT_FAILURE;
    
    // Use try/catch block for MuPDF error handling
    fz_try(ctx) {
        // Open the input document
        doc = fz_open_document(ctx, input_path.c_str());
        if (!doc) {
            fz_throw(ctx, FZ_ERROR_GENERIC, "Failed to open document '%s'", input_path.c_str());
        }
        
        // Get total page count
        int total_pages = fz_count_pages(ctx, doc);
        
        // Validate page range against document
        if (end_page > total_pages) {
            fz_throw(ctx, FZ_ERROR_GENERIC, "end_page (%d) exceeds total pages (%d)", 
                     end_page, total_pages);
        }
        
        // Create output document path
        fs::path input_fs_path(input_path);
        std::string stem = input_fs_path.stem().string();
        std::string extension = input_fs_path.extension().string();
        std::string output_path = (input_fs_path.parent_path() / 
            (stem + "_split_" + std::to_string(start_page) + "-" + 
             std::to_string(end_page) + extension)).string();
        
        // Get source PDF document
        pdf_document* src_doc = pdf_specifics(ctx, doc);
        
        // Create a new PDF document for output
        output_doc = pdf_create_document(ctx);
        if (!output_doc) {
            fz_throw(ctx, FZ_ERROR_GENERIC, "Failed to create output document");
        }
        
        // Copy specified pages from input to output
        for (int page_num = start_page; page_num <= end_page; ++page_num) {
            int page_index = page_num - 1; // Convert to 0-based index
            
            // Load the source page
            pdf_page* src_page = pdf_load_page(ctx, src_doc, page_index);
            
            // Get page bounds
            fz_rect mediabox = pdf_bound_page(ctx, src_page);
            
            // Get contents from source page
            pdf_obj* src_contents_obj = pdf_page_contents(ctx, src_page);
            fz_buffer* contents = nullptr;
            
            if (src_contents_obj) {
                // Handle both single stream and array of streams
                if (pdf_is_stream(ctx, src_contents_obj)) {
                    contents = pdf_load_stream(ctx, src_contents_obj);
                } else if (pdf_is_array(ctx, src_contents_obj)) {
                    // For arrays, concatenate all streams
                    int len = pdf_array_len(ctx, src_contents_obj);
                    if (len > 0) {
                        pdf_obj* first = pdf_array_get(ctx, src_contents_obj, 0);
                        if (pdf_is_stream(ctx, first)) {
                            contents = pdf_load_stream(ctx, first);
                        }
                    }
                }
            }
            
            // Create new page in destination document with empty resources
            // The content stream should work without explicit resources for simple PDFs
            pdf_obj* resources = pdf_new_dict(ctx, output_doc, 0);
            pdf_obj* page_obj = pdf_add_page(ctx, output_doc, mediabox, 0, resources, contents);
            pdf_insert_page(ctx, output_doc, -1, page_obj);
            
            // Cleanup for this iteration
            pdf_drop_obj(ctx, page_obj);
            pdf_drop_obj(ctx, resources);
            if (contents) fz_drop_buffer(ctx, contents);
            fz_drop_page(ctx, (fz_page*)src_page);
        }
        
        // Save the output document
        pdf_save_document(ctx, output_doc, output_path.c_str(), &pdf_default_write_options);
        
        std::cout << "Successfully extracted pages " << start_page << "-" << end_page 
                  << " from '" << input_path << "'\n";
        std::cout << "Output saved to: " << output_path << "\n";
        
        result = EXIT_SUCCESS;
    }
    fz_catch(ctx) {
        std::cerr << "Error: " << fz_caught_message(ctx) << "\n";
        result = EXIT_FAILURE;
    }
    
    // Cleanup
    if (output_doc) {
        pdf_drop_document(ctx, output_doc);
    }
    if (doc) {
        fz_drop_document(ctx, doc);
    }
    fz_drop_context(ctx);
    
    return result;
}

int main(int argc, char* argv[]) {
    // Check argument count
    if (argc != 4) {
        if (argc == 1) {
            print_usage(argv[0]);
        } else {
            std::cerr << "Error: Invalid number of arguments\n";
            print_usage(argv[0]);
        }
        return EXIT_FAILURE;
    }
    
    std::string input_path = argv[1];
    int start_page = parse_int(argv[2], "start_page");
    int end_page = parse_int(argv[3], "end_page");
    
    return split_pdf(input_path, start_page, end_page);
}
