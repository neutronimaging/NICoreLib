# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tLogging tst_logging.cpp LIBRARIES kipl)
target_include_directories(tLogging PRIVATE ../../kipl/include)
