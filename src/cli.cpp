#include "cli.hpp"

#include <filesystem>
#include <sstream>

namespace {

bool parse_int(const std::string& raw, int* value) {
    if (raw.empty()) {
        return false;
    }
    size_t idx = 0;
    try {
        int parsed = std::stoi(raw, &idx);
        if (idx != raw.size()) {
            return false;
        }
        *value = parsed;
        return true;
    } catch (...) {
        return false;
    }
}

std::string default_output_path(const std::string& input, int start_page, int end_page) {
    std::filesystem::path input_path(input);
    std::filesystem::path parent = input_path.parent_path();
    std::string stem = input_path.stem().string();
    std::ostringstream name;
    name << stem << "_" << start_page << "_" << end_page << ".pdf";
    return (parent / name.str()).string();
}

}  // namespace

namespace cli {

bool parse_args(int argc, char** argv, ParsedArgs* out, std::string* error) {
    if (argc != 4) {
        if (error != nullptr) {
            *error = "Expected exactly 3 arguments.";
        }
        return false;
    }

    ParsedArgs parsed;
    parsed.input_pdf = argv[1];

    if (!parse_int(argv[2], &parsed.start_page)) {
        if (error != nullptr) {
            *error = "Invalid start_page: must be an integer.";
        }
        return false;
    }

    if (!parse_int(argv[3], &parsed.end_page)) {
        if (error != nullptr) {
            *error = "Invalid end_page: must be an integer.";
        }
        return false;
    }

    if (parsed.start_page < 1 || parsed.end_page < 1) {
        if (error != nullptr) {
            *error = "Page numbers must be >= 1.";
        }
        return false;
    }

    if (parsed.end_page < parsed.start_page) {
        if (error != nullptr) {
            *error = "Invalid range: end_page must be >= start_page.";
        }
        return false;
    }

    parsed.output_pdf = default_output_path(parsed.input_pdf, parsed.start_page, parsed.end_page);

    *out = parsed;
    return true;
}

std::string usage(const std::string& program_name) {
    return "Usage: " + program_name + " <input_pdf> <start_page> <end_page>";
}

}  // namespace cli
