#pragma once

#include <string>

namespace pdf_splitter {

struct SplitResult {
    bool ok;
    std::string error;
};

SplitResult split_pdf_range(const std::string& input_path,
                            const std::string& output_path,
                            int start_page,
                            int end_page);

int count_pdf_pages(const std::string& input_path, std::string* error);

}  // namespace pdf_splitter
