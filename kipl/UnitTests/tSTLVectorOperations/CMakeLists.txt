# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tSTLVectorOperations tst_stlvecoperations.cpp LIBRARIES kipl)
target_include_directories(tSTLVectorOperations PRIVATE ../../kipl/include)
