# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tSubImage tst_subimage.cpp LIBRARIES kipl)
target_include_directories(tSubImage PRIVATE ../../kipl/include)
