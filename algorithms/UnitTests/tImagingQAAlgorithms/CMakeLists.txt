# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tImagingQAAlgorithms tst_ImagingQAAlgorithms.cpp LIBRARIES kipl ImagingQAAlgorithms)
target_include_directories(tImagingQAAlgorithms PRIVATE ../../../kipl/kipl/include ../../ImagingQAAlgorithms)
