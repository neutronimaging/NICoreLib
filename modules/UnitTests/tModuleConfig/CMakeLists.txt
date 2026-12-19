# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt).
# Tests ConfigBase and ModuleLibNameManager through DummyConfig; no ReconFramework.
nicore_add_gtest(tModuleConfig tst_configbasetest.cpp dummyconfig.cpp LIBRARIES kipl ModuleConfig)
target_include_directories(tModuleConfig PRIVATE ../../../kipl/kipl/include ../../ModuleConfig/include)
