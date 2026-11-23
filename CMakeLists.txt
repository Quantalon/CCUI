cmake_minimum_required(VERSION 3.14)

project(ccui
    VERSION 1.4.0
    DESCRIPTION "C++17 header-only wrapper for CUI"
    LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CCUI_IS_TOP_LEVEL ON)
else()
    set(CCUI_IS_TOP_LEVEL OFF)
endif()

option(CCUI_BUILD_EXAMPLES "Build the examples" ${CCUI_IS_TOP_LEVEL})
option(CCUI_BUILD_TESTS "Build the tests" ${CCUI_IS_TOP_LEVEL})
option(CCUI_USE_SYSTEM_CUI "Use an installed CUI package instead of the CUI/ submodule" OFF)

# --- CUI: the C library CCUI wraps -----------------------------------------
# The CUI checkout lives in CUI/ (a git submodule). An installed package wins
# only when asked for, or when the submodule is missing. CCUI 1.4 needs CUI 1.4
# or newer; include/ccui/core.hpp errors out on an older header.
if(NOT TARGET cui::cui)
    if(CCUI_USE_SYSTEM_CUI)
        find_package(cui 1.4 CONFIG REQUIRED)
    elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/CUI/CMakeLists.txt")
        add_subdirectory(CUI)
    else()
        message(STATUS "CCUI: CUI/ is missing, falling back to find_package(cui CONFIG)")
        find_package(cui 1.4 CONFIG REQUIRED)
    endif()
endif()

# --- the header-only wrapper ----------------------------------------------
add_library(ccui INTERFACE)
add_library(ccui::ccui ALIAS ccui)
target_link_libraries(ccui INTERFACE cui::cui)
target_compile_features(ccui INTERFACE cxx_std_17)
target_include_directories(ccui INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

# --- examples --------------------------------------------------------------
# The examples are window apps: they need CUI's app layer. CUI_WITH_APP is
# defined when the CUI subdirectory is used; an installed CUI has it built in.
if(CCUI_BUILD_EXAMPLES)
    if(DEFINED CUI_WITH_APP AND NOT CUI_WITH_APP)
        message(STATUS "CCUI: examples skipped, CUI_WITH_APP is OFF")
    else()
        add_subdirectory(examples)
    endif()
endif()

# --- tests -----------------------------------------------------------------
if(CCUI_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# --- install ---------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS ccui EXPORT ccuiTargets)
install(DIRECTORY include/ccui DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT ccuiTargets NAMESPACE ccui:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ccui)

include(CMakePackageConfigHelpers)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/ccuiConfig.cmake
    "include(CMakeFindDependencyMacro)\nfind_dependency(cui 1.4 CONFIG)\ninclude(\"\${CMAKE_CURRENT_LIST_DIR}/ccuiTargets.cmake\")\n")
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/ccuiConfigVersion.cmake COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/ccuiConfig.cmake ${CMAKE_CURRENT_BINARY_DIR}/ccuiConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ccui)

# pkg-config: CCUI is header-only, CUI supplies the library and its flags.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/ccui.pc
"prefix=\${pcfiledir}/../..
includedir=\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}

Name: ccui
Description: ${PROJECT_DESCRIPTION}
Version: ${PROJECT_VERSION}
Requires: cui >= 1.4
Cflags: -I\${includedir}
")
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/ccui.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
