# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tkiplfilters tst_kiplfilters.cpp LIBRARIES kipl OpenBLAS::OpenBLAS)
target_include_directories(tkiplfilters PRIVATE ../../kipl/include)
