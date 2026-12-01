# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tkiplbase tst_kiplbase.cpp LIBRARIES kipl)
target_include_directories(tkiplbase PRIVATE ../../kipl/include)
