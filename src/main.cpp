#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <filesystem>
#include "PdfSplitter.hpp"

namespace fs = std::filesystem;

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: pdf_split <input_file> <start_page> <end_page>" << std::endl;
        return 1;
    }

    std::string inputPath = argv[1];
    int startPage = 0;
    int endPage = 0;

    try {
        startPage = std::stoi(argv[2]);
        endPage = std::stoi(argv[3]);
    } catch (...) {
        std::cerr << "Error: Page numbers must be integers." << std::endl;
        return 1;
    }

    if (startPage <= 0 || endPage <= 0) {
        std::cerr << "Error: Start and end pages must be positive integers." << std::endl;
        return 1;
    }
    
    if (startPage > endPage) {
        std::cerr << "Error: Start page cannot be greater than end page." << std::endl;
        return 1;
    }

    // Generate output filename
    fs::path p(inputPath);
    std::string filename = p.stem().string();
    std::string extension = p.extension().string();
    if (extension.empty()) extension = ".pdf";
    
    std::string outputFilename = filename + "_" + std::to_string(startPage) + "-" + std::to_string(endPage) + extension;
    fs::path outputPath = p.parent_path() / outputFilename;

    try {
        PdfSplitter::split(inputPath, outputPath.string(), startPage, endPage);
        std::cout << "Successfully created " << outputPath.string() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
