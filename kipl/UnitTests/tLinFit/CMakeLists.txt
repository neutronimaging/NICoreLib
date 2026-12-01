# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tLinFit tst_tlinfittest.cpp LIBRARIES kipl)
target_include_directories(tLinFit PRIVATE ../../kipl/include)
