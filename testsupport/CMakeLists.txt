# GoogleTest support for the unit tests (migration from Qt Test, one test program at a time).
#   nicore_test_support: GTest::gtest_main + nicore_test.h + NICORE_TEST_DATA_DIR
#   nicore_add_gtest(<target> <sources...> LIBRARIES <libs...> [ENVIRONMENT <VAR=value>]): test program, one CTest
#   case per TEST(); ENVIRONMENT is set for every case (ctest ENVIRONMENT property)
find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

add_library(nicore_test_support INTERFACE)
target_include_directories(nicore_test_support INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nicore_test_support INTERFACE GTest::gtest_main)
# TestData is a sibling of the source checkout (as for the Qt Test programs)
get_filename_component(NICORE_TEST_DATA_DIR "${PROJECT_SOURCE_DIR}/../TestData" ABSOLUTE)
target_compile_definitions(nicore_test_support INTERFACE NICORE_TEST_DATA_DIR="${NICORE_TEST_DATA_DIR}")

function(nicore_add_gtest target)
  cmake_parse_arguments(ARG "" "" "LIBRARIES;ENVIRONMENT" ${ARGN})
  add_executable(${target} ${ARG_UNPARSED_ARGUMENTS})
  target_link_libraries(${target} PRIVATE nicore_test_support ${ARG_LIBRARIES})
  # PRE_TEST: the program is listed when ctest runs (same environment as the test itself), not at build time.
  # Working directory: the caller's binary folder, as for the Qt Test programs (add_test default).
  if(ARG_ENVIRONMENT)
    gtest_discover_tests(${target} DISCOVERY_MODE PRE_TEST PROPERTIES ENVIRONMENT "${ARG_ENVIRONMENT}")
  else()
    gtest_discover_tests(${target} DISCOVERY_MODE PRE_TEST)
  endif()
endfunction()

nicore_add_gtest(tTestSupport tests/tst_compare.cpp tests/tst_timed.cpp)
