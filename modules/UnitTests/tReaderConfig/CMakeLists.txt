# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tReaderConfig tst_treaderconfigtest.cpp LIBRARIES kipl ReaderConfig ImagingAlgorithms)
target_include_directories(tReaderConfig PRIVATE ../../../kipl/kipl/include ../../../algorithms/ImagingAlgorithms/include ../../ReaderConfig)
