# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tHistogram tst_histogram.cpp LIBRARIES kipl)
target_include_directories(tHistogram PRIVATE ../../kipl/include)
