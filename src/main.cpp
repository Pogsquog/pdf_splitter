#include "pdf_splitter.hpp"
#include <iostream>
#include <cstdlib>

static void print_usage(const char* program) {
    std::cerr << "Usage: " << program << " <input.pdf> <start_page> <end_page>\n"
              << "\n"
              << "Split a PDF file by extracting pages from start_page to end_page (inclusive).\n"
              << "Pages are 0-indexed.\n"
              << "\n"
              << "Example:\n"
              << "  " << program << " my.pdf 6 8\n"
              << "  Creates: my_split_6-8.pdf containing pages 6, 7, and 8\n";
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    const char* input_path = argv[1];
    int start_page = std::atoi(argv[2]);
    int end_page = std::atoi(argv[3]);

    PdfSplitter splitter;

    try {
        auto result = splitter.split(input_path, start_page, end_page);
        std::cout << "Created: " << result.output_path
                  << " (" << result.pages_extracted << " pages)\n";
        return EXIT_SUCCESS;
    } catch (const PdfSplitter::Error& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return EXIT_FAILURE;
    }
}
