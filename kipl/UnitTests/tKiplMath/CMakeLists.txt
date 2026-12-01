# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tKiplMath tst_tkiplmathtest.cpp LIBRARIES kipl)
target_include_directories(tKiplMath PRIVATE ../../kipl/include)
