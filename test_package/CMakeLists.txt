cmake_minimum_required(VERSION 3.15)
project(test_package LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(NICoreLib REQUIRED CONFIG)

add_executable(test_package test_package.cpp)
target_link_libraries(test_package PRIVATE
    nicorelib::kipl
    nicorelib::ModuleConfig
    nicorelib::ImagingAlgorithms
    nicorelib::AdvancedFilters
    nicorelib::ImagingQAAlgorithms
    nicorelib::ReaderConfig)
