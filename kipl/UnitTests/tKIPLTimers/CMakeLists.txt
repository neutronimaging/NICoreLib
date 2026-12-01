# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
# OPENBLAS_NUM_THREADS=1: test_BasicTiming compares process CPU time with wall time. ctest runs each TEST() in its own
# process, so OpenBLAS's worker threads, which spin for a while after start-up, add their CPU time to the measurement
# (in the Qt Test program, test_case1 ran first and they were idle by then).
nicore_add_gtest(tkipltimer tst_timertests.cpp LIBRARIES kipl ENVIRONMENT OPENBLAS_NUM_THREADS=1)
target_include_directories(tkipltimer PRIVATE ../../kipl/include)
