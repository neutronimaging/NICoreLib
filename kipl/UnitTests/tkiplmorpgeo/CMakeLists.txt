# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tkiplmorpgeo tst_morphgeo.cpp LIBRARIES kipl)
target_include_directories(tkiplmorpgeo PRIVATE ../../kipl/include)
