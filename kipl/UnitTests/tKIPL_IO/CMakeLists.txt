# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tKIPL_IO tst_kipl_io.cpp LIBRARIES kipl)
target_include_directories(tKIPL_IO PRIVATE ../../kipl/include)
