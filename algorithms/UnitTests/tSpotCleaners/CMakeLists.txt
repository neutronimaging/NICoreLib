# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tSpotCleaners tst_spotcleaners.cpp LIBRARIES kipl ImagingAlgorithms)
target_include_directories(tSpotCleaners PRIVATE ../../../kipl/kipl/include ../../ImagingAlgorithms/include)
