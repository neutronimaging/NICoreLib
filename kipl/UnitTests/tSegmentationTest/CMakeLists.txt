# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tSegmentationTest tst_kiplsegmentation.cpp LIBRARIES kipl)
target_include_directories(tSegmentationTest PRIVATE ../../kipl/include)
