add_executable(picoui_sim main.c)
target_link_libraries(picoui_sim PRIVATE showcase SDL2::SDL2)
if(APPLE)
    set_target_properties(picoui_sim PROPERTIES MACOSX_BUNDLE TRUE
        OUTPUT_NAME PicoUI MACOSX_BUNDLE_GUI_IDENTIFIER "local.picoui.simulator")
endif()
