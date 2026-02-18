add_library(pdf_splitter_lib PdfSplitter.cpp)
target_include_directories(pdf_splitter_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pdf_splitter_lib PRIVATE ${MUPDF_LIBRARIES} ${MUPDF_DEPS_LIBRARIES})

add_executable(pdf_split main.cpp)
target_link_libraries(pdf_split PRIVATE pdf_splitter_lib ${MUPDF_LIBRARIES} ${MUPDF_DEPS_LIBRARIES})
