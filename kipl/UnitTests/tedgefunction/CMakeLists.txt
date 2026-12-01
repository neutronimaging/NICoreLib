# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tedgefunction tst_tedgefunction.cpp LIBRARIES kipl)
target_include_directories(tedgefunction PRIVATE ../../kipl/include)
