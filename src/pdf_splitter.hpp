#ifndef PDF_SPLITTER_HPP
#define PDF_SPLITTER_HPP

#include <string>
#include <stdexcept>

class PdfSplitter {
public:
    struct Result {
        std::string output_path;
        int pages_extracted;
    };

    struct Error : std::runtime_error {
        using std::runtime_error::runtime_error;
    };

    Result split(const std::string& input_path, int start_page, int end_page);
    Result split(const std::string& input_path, const std::string& output_path, int start_page, int end_page);

private:
    std::string generate_output_path(const std::string& input_path, int start_page, int end_page);
    void validate_page_range(int total_pages, int start_page, int end_page);
};

#endif
