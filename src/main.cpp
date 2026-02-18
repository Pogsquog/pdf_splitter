#include "cli.hpp"
#include "pdf_splitter.hpp"

#include <iostream>

int main(int argc, char** argv) {
    cli::ParsedArgs args;
    std::string parse_error;
    if (!cli::parse_args(argc, argv, &args, &parse_error)) {
        std::cerr << parse_error << "\n";
        std::cerr << cli::usage(argc > 0 ? argv[0] : "pdf_split") << "\n";
        return 1;
    }

    std::string count_error;
    int pages = pdf_splitter::count_pdf_pages(args.input_pdf, &count_error);
    if (pages <= 0) {
        std::cerr << count_error << "\n";
        return 1;
    }

    if (args.end_page > pages) {
        std::cerr << "Invalid range: requested pages " << args.start_page << "-" << args.end_page
                  << " but document has " << pages << " pages.\n";
        return 1;
    }

    pdf_splitter::SplitResult result =
        pdf_splitter::split_pdf_range(args.input_pdf, args.output_pdf, args.start_page, args.end_page);

    if (!result.ok) {
        std::cerr << result.error << "\n";
        return 1;
    }

    std::cout << "Wrote: " << args.output_pdf << "\n";
    return 0;
}
