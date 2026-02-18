#pragma once
#include <string>

class PdfSplitter {
public:
    static void split(const std::string& inputPath, const std::string& outputPath, int startPage, int endPage);
};
