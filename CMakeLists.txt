# define minimum cmake version
cmake_minimum_required(VERSION 3.30)

# The version is taken from the git tags (conanfile.py set_version, git describe below); this one is
# only the fallback for source copies without git: keep it at the latest release tag.
project(NICoreLib VERSION 4.5.1 LANGUAGES CXX)

option(BUILD_TESTS "Build the unit tests (GoogleTest, and Qt6::Test for those not migrated yet)" ON)
option(BUILD_PYTHON "Build the pybind11 python modules" ON)
option(BUILD_SHARED_LIBS "Build the libraries as shared libraries (Conan option shared)" ON)

# Windows, static libraries: the classes are declared __declspec(dllimport) unless the library's
# <NAME>_LIBRARY macro is defined, which would leave unresolved __imp_ symbols between the static
# libraries. Define all of them (dllexport, as for kipl-timage); conanfile.py passes the same
# definitions to consumers of the static package.
if(WIN32 AND NOT BUILD_SHARED_LIBS)
  add_compile_definitions(KIPL_LIBRARY IMAGINGALGORITHMS_LIBRARY ADVANCEDFILTERS_LIBRARY
                          IMAGINGQAALGORITHMS_LIBRARY MODULECONFIG_LIBRARY READERCONFIG_LIBRARY)
endif()

set(CMAKE_FIND_DEBUG_MODE OFF)
# require C++20
if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
endif(NOT DEFINED CMAKE_CXX_STANDARD)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE
      "Release"
      CACHE
        STRING
        "Choose the type of build, options are: Debug Release RelWithDebInfo MinSizeRel."
        FORCE
  )
endif(NOT CMAKE_BUILD_TYPE)

if(BUILD_TESTS AND DEFINED ENV{QTPATH})
  file(TO_CMAKE_PATH "$ENV{QTPATH}/lib/cmake/;${CMAKE_BINARY_DIR}/generators" PREFIX_PATH)
else()
  file(TO_CMAKE_PATH "${CMAKE_BINARY_DIR}/generators" PREFIX_PATH)
endif()
file(TO_CMAKE_PATH "${PROJECT_SOURCE_DIR}/cmake/;${CMAKE_BINARY_DIR}/generators" MODULE_PATH)

# For wheel builds, Conan generators are placed in the source tree by cibuildwheel's before-build
if(SKBUILD AND EXISTS "${PROJECT_SOURCE_DIR}/generators")
  list(APPEND PREFIX_PATH "${PROJECT_SOURCE_DIR}/generators")
  list(APPEND MODULE_PATH "${PROJECT_SOURCE_DIR}/generators")
endif()

# Set environment variables so that CMAKE can find the packages
set(CMAKE_PREFIX_PATH ${CMAKE_PREFIX_PATH} ${PREFIX_PATH})
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${MODULE_PATH})
message("CMAKE_PREFIX_PATH is: ${CMAKE_PREFIX_PATH}")
message("CMAKE_MODULE_PATH is: ${CMAKE_MODULE_PATH}")
message("QTPATH is: $ENV{QTPATH}")
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG TRUE)
if(BUILD_PYTHON)
  find_package(Python3 COMPONENTS Interpreter Development.Module)
  find_package(pybind11 REQUIRED)
endif()

find_package(Armadillo REQUIRED)
find_package(libxml2 REQUIRED)
find_package(OpenBLAS REQUIRED)
find_package(TIFF REQUIRED)
find_package(FFTW3 REQUIRED)
find_package(cfitsio REQUIRED)
find_package(ZLIB REQUIRED)
find_package(HDF5 REQUIRED)

if (WIN32)
  find_package(dirent)
endif()

if (WIN32)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/Release)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib/Release)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/Release)
elseif (LINUX)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
elseif (APPLE)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
  include_directories(${CMAKE_LIBRARY_OUTPUT_DIRECTORY})
  if(CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64")
    # sse2neon provides SSE intrinsics on ARM. conanfile.py copies it from the Conan package to
    # <lib folder>/sse2neon (an include directory, above); Homebrew's copy is only a fallback.
    find_path(SSE2NEON_INCLUDE_DIR sse2neon/sse2neon.h
      HINTS /opt/homebrew/include /usr/local/include)
    if(SSE2NEON_INCLUDE_DIR)
      include_directories(${SSE2NEON_INCLUDE_DIR})
    endif()
  endif()
endif()

# The sub-project CMakeLists.txt files come from imagingsuite/core and refer to
# headers as ../../../core/<module>/... . Those paths do not exist in this
# repository, so the include directories are provided here for all targets.
include_directories(
  ${PROJECT_SOURCE_DIR}/kipl/kipl/include
  ${PROJECT_SOURCE_DIR}/modules/ModuleConfig/include
  ${PROJECT_SOURCE_DIR}/modules/ReaderConfig
  ${PROJECT_SOURCE_DIR}/algorithms/ImagingAlgorithms/include
)

if(BUILD_PYTHON AND "${Python3_VERSION_MAJOR}.${Python3_VERSION_MINOR}" VERSION_LESS "3.5")
  message(
    FATAL_ERROR
      "Python v3 interpreter must be greater than or equal to 3.5. Found ${Python3_VERSION_MAJOR}.${Python3_VERSION_MINOR}"
  )
endif()

include(CTest)

# Get version from git-describe
execute_process(
  COMMAND git describe --tag
  WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
  RESULT_VARIABLE HAVE_GIT_VERSION_INFO
  OUTPUT_VARIABLE GIT_VERSION_INFO
  OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET
)
if(${HAVE_GIT_VERSION_INFO} EQUAL 0)
  message(STATUS "Got version from Git: ${GIT_VERSION_INFO}")
  add_definitions(-DVERSION="${GIT_VERSION_INFO}")
  add_definitions(-DIMGSUITE_VERSION="${GIT_VERSION_INFO}")
endif()

if(WIN32)
add_compile_options(
  /openmp
  /O2
  )
else()
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fno-omit-frame-pointer")
  add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -Wunused
    -Wshadow
    -Winit-self
    -Wpointer-arith
    -Woverloaded-virtual
    -Wold-style-cast
    -Wcast-qual
    -Wcast-align
  )
  add_compile_options(
    $<$<COMPILE_LANGUAGE:CXX>:-Woverloaded-virtual>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-operator-names>
  )
endif()

set(PYTHONDIR kipl)
set(INCLUDEDIR ${CMAKE_INSTALL_INCLUDEDIR})

set(EXPORT_NAME ${PROJECT_NAME}-targets)

set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)
SET(CMAKE_SKIP_BUILD_RPATH FALSE)
SET(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
set(CMAKE_BUILD_RPATH_USE_ORIGIN TRUE)

if(SKBUILD)
  # Wheel builds: all libs installed to same directory
  if(NOT APPLE)
    set(CMAKE_INSTALL_RPATH $ORIGIN)
  else()
    set(CMAKE_INSTALL_RPATH @loader_path)
  endif()
elseif(NOT APPLE)
  set(CMAKE_INSTALL_RPATH $ORIGIN/../lib)
else()
  set(CMAKE_INSTALL_RPATH @loader_path/../lib @loader_path/lib @loader_path)
endif()
# turn on testing
enable_testing()

# The unit tests locate TestData with paths relative to their build directory
# (../../../../../../TestData) that were written for the imagingsuite tree, where
# this code lives in core/. Placing the test build directories under core/
# reproduces that depth, so the tests find <parent of build folder>/TestData.
function(add_test_subdirectory dir)
  add_subdirectory(${dir} ${CMAKE_BINARY_DIR}/core/${dir})
endfunction()

# Core libraries
add_subdirectory(kipl/kipl)

# Unit tests: GoogleTest (testsupport/, migrated programs) and Qt6::Test (the others, until migrated)
if(BUILD_TESTS)
  add_subdirectory(testsupport)
  add_test_subdirectory(kipl/UnitTests/tAlgorithms)
  add_test_subdirectory(kipl/UnitTests/tDirAnalysis)
  add_test_subdirectory(kipl/UnitTests/tLogging)
  add_test_subdirectory(kipl/UnitTests/tSTLVectorOperations)
  add_test_subdirectory(kipl/UnitTests/tkiplfilters)
  add_test_subdirectory(kipl/UnitTests/tFillHole)
  add_test_subdirectory(kipl/UnitTests/tImageOperators)
  add_test_subdirectory(kipl/UnitTests/tIndex2Coord)
  add_test_subdirectory(kipl/UnitTests/tKIPL_IO)
  add_test_subdirectory(kipl/UnitTests/tNoiseImage)
  add_test_subdirectory(kipl/UnitTests/tedgefunction)
  add_test_subdirectory(kipl/UnitTests/tkiplbasetest)
  add_test_subdirectory(kipl/UnitTests/tKIPLTimers)
  add_test_subdirectory(kipl/UnitTests/tKIPLbaseTImage)
  add_test_subdirectory(kipl/UnitTests/tThreadPool)
  add_test_subdirectory(kipl/UnitTests/tKiplMath)
  add_test_subdirectory(kipl/UnitTests/tKIPLMathFunctions)
  add_test_subdirectory(kipl/UnitTests/tLinFit)
  add_test_subdirectory(kipl/UnitTests/tKIPLHistogram)
  add_test_subdirectory(kipl/UnitTests/tSubImage)
endif()

add_subdirectory(algorithms/ImagingAlgorithms)
if(BUILD_TESTS)
  add_test_subdirectory(algorithms/UnitTests/tImagingAlgorithms)
  add_test_subdirectory(algorithms/UnitTests/tSpotCleaners)
endif()

add_subdirectory(algorithms/AdvancedFilters)
# add_subdirectory(algorithms/UnitTests/tKiplAdvFilters) # development stuff
# add_subdirectory(algorithms/UnitTests/tAdvancedFilters) # development stuff

add_subdirectory(algorithms/ImagingQAAlgorithms)
if(BUILD_TESTS)
  add_test_subdirectory(algorithms/UnitTests/tImagingQAAlgorithms)
endif()

add_subdirectory(modules/ModuleConfig)
# modules/UnitTests/tModuleConfig needs ReconFramework (imagingsuite/frameworks)
# modules/ReaderGUI needs QtAddons (imagingsuite/GUI); both are built in imagingsuite

add_subdirectory(modules/ReaderConfig)
if(BUILD_TESTS)
  add_test_subdirectory(modules/UnitTests/tReaderConfig)
endif()

# Binder modules
if(BUILD_PYTHON)
  add_subdirectory(algorithms/pyimgalg)
  add_subdirectory(algorithms/pyadvancedfilters)
  add_subdirectory(modules/pyimgio)
endif()
