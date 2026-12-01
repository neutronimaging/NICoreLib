# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tDirAnalysis tst_tdiranalysistest.cpp LIBRARIES kipl)
target_include_directories(tDirAnalysis PRIVATE ../../kipl/include)
