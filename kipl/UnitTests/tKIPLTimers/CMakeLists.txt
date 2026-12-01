# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tkipltimer tst_timertests.cpp LIBRARIES kipl)
target_include_directories(tkipltimer PRIVATE ../../kipl/include)
