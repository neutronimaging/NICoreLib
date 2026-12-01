# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tImagingAlgorithms tst_testImagingAlgorithms.cpp LIBRARIES kipl ImagingAlgorithms)
target_include_directories(tImagingAlgorithms PRIVATE ../../../kipl/kipl/include ../../ImagingAlgorithms/include)
