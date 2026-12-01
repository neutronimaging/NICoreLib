# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tMathFunctions tst_MathFunctions.cpp LIBRARIES kipl)
target_include_directories(tMathFunctions PRIVATE ../../kipl/include)
