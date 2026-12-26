add_executable(picoui_sim main.c)
target_link_libraries(picoui_sim PRIVATE picoui_settings showcase SDL2::SDL2)
if(APPLE)
    set_target_properties(picoui_sim PROPERTIES MACOSX_BUNDLE TRUE
        XCODE_GENERATE_SCHEME TRUE XCODE_SCHEME_ARGUMENTS "--example;settings"
        OUTPUT_NAME PicoUI MACOSX_BUNDLE_GUI_IDENTIFIER "local.picoui.simulator")
endif()
