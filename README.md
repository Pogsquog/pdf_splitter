# pdf_splitter

A c++ based command line application which allows PDFs to be split,
based upon page number, producing a new PDF containing just those pages

# example usage

split out pages 6 to 8 inclusive from my.pdf 
```bash
pdf_split my.pdf 6 8
```

# dependencies

uses muPDF for PDF processing https://github.com/ArtifexSoftware/mupdf

# build

uses cmake with simple and clear configuration
dockerised build with bash script helper, for repeatable builds
options to build with various sanitizers

#CI/CD

github automated test and build for releases

# test

automated testing with coverage

# version control

version control using git with suitable .gitignore

