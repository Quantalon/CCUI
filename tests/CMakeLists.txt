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
