# GoogleTest version of the former Qt Test program (nicore_add_gtest: testsupport/CMakeLists.txt)
# nonlocalmeans.cpp is not part of the AdvancedFilters library (development code); the test compiles it itself, with
# the library's export definition so that its symbols are defined, not imported (Windows).
set(NLM_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/../../AdvancedFilters/nonlocalmeans.cpp)
nicore_add_gtest(tAdvancedFilters tst_tadvancedfilterstest.cpp ${NLM_SOURCE} LIBRARIES kipl AdvancedFilters)
set_source_files_properties(${NLM_SOURCE} TARGET_DIRECTORY tAdvancedFilters PROPERTIES COMPILE_DEFINITIONS ADVANCEDFILTERS_LIBRARY)
target_include_directories(tAdvancedFilters PRIVATE ../../../kipl/kipl/include ../../AdvancedFilters)
