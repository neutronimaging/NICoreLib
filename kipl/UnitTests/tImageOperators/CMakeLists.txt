# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tImageOperators tst_timageoperatorstest.cpp LIBRARIES kipl)
target_include_directories(tImageOperators PRIVATE ../../kipl/include)
