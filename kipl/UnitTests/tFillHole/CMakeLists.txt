# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tFillHole tst_fillholetest.cpp LIBRARIES kipl)
target_include_directories(tFillHole PRIVATE ../../kipl/include)
