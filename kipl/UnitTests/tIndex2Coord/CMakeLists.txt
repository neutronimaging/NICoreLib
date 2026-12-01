# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tIndex2Coord tst_tindex2coordtest.cpp LIBRARIES kipl)
target_include_directories(tIndex2Coord PRIVATE ../../kipl/include)
