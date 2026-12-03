# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tkiplFFT tst_kiplfft.cpp LIBRARIES kipl)
target_include_directories(tkiplFFT PRIVATE ../../kipl/include)
