# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tkiplmorphalgorithms tst_kiplmorphalgorithms.cpp LIBRARIES kipl)
target_include_directories(tkiplmorphalgorithms PRIVATE ../../kipl/include)
