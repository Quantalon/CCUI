cmake_minimum_required(VERSION 3.14)

project(ccui
    VERSION 1.6.0
    DESCRIPTION "C++17 header-only wrapper for CUI"
    LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(IS_STANDALONE ON)
else()
    set(IS_STANDALONE OFF)
endif()

option(CCUI_BUILD_EXAMPLES "Build the examples" ${IS_STANDALONE})
option(CCUI_BUILD_TESTS "Build the tests" ${IS_STANDALONE})

add_subdirectory(CUI)

add_library(ccui INTERFACE)
add_library(ccui::ccui ALIAS ccui)
target_link_libraries(ccui INTERFACE cui::cui)
target_compile_features(ccui INTERFACE cxx_std_17)
target_include_directories(ccui INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

if(CCUI_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(CCUI_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
