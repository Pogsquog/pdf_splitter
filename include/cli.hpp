#pragma once

#include <string>

namespace cli {

struct ParsedArgs {
    std::string input_pdf;
    std::string output_pdf;
    int start_page;
    int end_page;
};

bool parse_args(int argc, char** argv, ParsedArgs* out, std::string* error);
std::string usage(const std::string& program_name);

}  // namespace cli
