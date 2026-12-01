# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tKIPLbaseTImage tst_tkiplbasetimagetest.cpp LIBRARIES kipl)
target_include_directories(tKIPLbaseTImage PRIVATE ../../kipl/include)
