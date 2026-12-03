# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tkiplmorphologytest tst_kiplmorphologytest.cpp LIBRARIES kipl)
target_include_directories(tkiplmorphologytest PRIVATE ../../kipl/include)
