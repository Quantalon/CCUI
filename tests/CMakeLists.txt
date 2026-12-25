add_executable(ccui_test ccui_test.cpp)
target_link_libraries(ccui_test PRIVATE ccui::ccui)

target_compile_definitions(ccui_test PRIVATE CCUI_TEST_APP)

if(MSVC)
    target_compile_options(ccui_test PRIVATE /W4 /utf-8)
else()
    target_compile_options(ccui_test PRIVATE -Wall -Wextra)
endif()

add_test(NAME ccui_test COMMAND ccui_test)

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
