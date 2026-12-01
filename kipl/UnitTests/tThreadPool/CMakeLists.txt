# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
nicore_add_gtest(tThreadPool tst_ThreadPool.cpp dummyprocessor.cpp dummyprocessor.h LIBRARIES kipl)
target_include_directories(tThreadPool PRIVATE ../../kipl/include)
