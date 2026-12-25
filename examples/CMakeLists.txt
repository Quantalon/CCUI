# The examples are the CUI examples from CUI/examples, written again in C++
# with CCUI. Each one keeps the layout, the state and the behavior of its C
# counterpart so the two can be compared side by side.

function(ccui_example name)
    add_executable(ccui_${name} ${name}.cpp ${ARGN})
    target_link_libraries(ccui_${name} PRIVATE ccui::ccui)
    set_target_properties(ccui_${name} PROPERTIES OUTPUT_NAME ${name})
    if(COMMAND cui_app_target)
        cui_app_target(ccui_${name})   # no console window on Windows, dead code stripped
    elseif(WIN32)
        # Same effect as CUI's cui_app_target() when CUI came from an unusual
        # place and did not define it.
        set_target_properties(ccui_${name} PROPERTIES WIN32_EXECUTABLE ON)
        if(MSVC)
            target_link_options(ccui_${name} PRIVATE /ENTRY:mainCRTStartup)
        else()
            target_link_options(ccui_${name} PRIVATE -mwindows)
        endif()
    endif()
    if(APPLE)
        set_target_properties(ccui_${name} PROPERTIES MACOSX_BUNDLE OFF)
    endif()
    if(MSVC)
        target_compile_options(ccui_${name} PRIVATE /W4 /utf-8)
        target_compile_definitions(ccui_${name} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(ccui_${name} PRIVATE -Wall -Wextra)
    endif()
endfunction()

ccui_example(hello)
ccui_example(todo)
ccui_example(settings)
ccui_example(notes)
ccui_example(mail)
ccui_example(tracker)
ccui_example(music)
ccui_example(finance)
ccui_example(dashboard)
ccui_example(assistant)
ccui_example(caffeine)
ccui_example(titlebar)
ccui_example(mindmap)
ccui_example(backdrop)
# The gallery mirrors CUI/examples/gallery.c, gallery_ui.c and gallery_more.c:
# one executable built from three translation units.
ccui_example(gallery gallery_ui.cpp gallery_more.cpp)
