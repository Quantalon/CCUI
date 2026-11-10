add_executable(ccui_test ccui_test.cpp)
target_link_libraries(ccui_test PRIVATE ccui::ccui)

if(DEFINED CUI_WITH_APP AND NOT CUI_WITH_APP)
    message(STATUS "CCUI: ccui_test built without the app compile checks (CUI_WITH_APP is OFF)")
else()
    target_compile_definitions(ccui_test PRIVATE CCUI_TEST_APP)
endif()

if(MSVC)
    target_compile_options(ccui_test PRIVATE /W4 /utf-8)
else()
    target_compile_options(ccui_test PRIVATE -Wall -Wextra)
endif()

add_test(NAME ccui_test COMMAND ccui_test)

# Every gallery page built headlessly with the software renderer. The example
# compiles the same page sources, so a page that stops building or crashes
# fails here without opening a window. The sources only need the core and the
# renderer, not CUI_WITH_APP.
add_executable(ccui_gallery_smoke
    gallery_smoke.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../examples/gallery_ui.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../examples/gallery_more.cpp)
target_include_directories(ccui_gallery_smoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../examples)
target_link_libraries(ccui_gallery_smoke PRIVATE ccui::ccui)

if(MSVC)
    target_compile_options(ccui_gallery_smoke PRIVATE /W4 /utf-8)
    target_compile_definitions(ccui_gallery_smoke PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(ccui_gallery_smoke PRIVATE -Wall -Wextra)
endif()

add_test(NAME ccui_gallery_smoke COMMAND ccui_gallery_smoke)
