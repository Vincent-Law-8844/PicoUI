add_executable(test_showcase test_showcase.c)
target_link_libraries(test_showcase PRIVATE showcase SDL2::SDL2)
add_executable(test_settings test_settings.c)
target_link_libraries(test_settings PRIVATE picoui_settings SDL2::SDL2)
set(screen_sizes 240x240 480x480 240x320 320x240 320x480 480x320 480x800 800x480)
foreach(size IN LISTS screen_sizes)
    string(REPLACE "x" ";" dimensions "${size}")
    add_test(NAME input_${size} COMMAND test_showcase ${dimensions})
    add_test(NAME settings_${size} COMMAND test_settings ${dimensions})
    set_tests_properties(input_${size} settings_${size} PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy" TIMEOUT 15)
endforeach()

add_executable(test_wheel test_wheel.c)
target_link_libraries(test_wheel PRIVATE picoui_settings SDL2::SDL2)
add_test(NAME wheel COMMAND test_wheel)
set_tests_properties(wheel PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy" TIMEOUT 15)

add_executable(test_palette test_palette.c)
target_link_libraries(test_palette PRIVATE picoui)
if(UNIX AND NOT APPLE)
    target_link_libraries(test_palette PRIVATE m)
endif()
add_test(NAME theme_palette COMMAND test_palette)

add_executable(test_quick test_quick.c)
target_link_libraries(test_quick PRIVATE picoui_settings SDL2::SDL2)
add_test(NAME settings_quick COMMAND test_quick)
set_tests_properties(settings_quick PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy" TIMEOUT 15)

add_test(NAME simulator_sizes COMMAND ${CMAKE_COMMAND}
    "-DSIM=$<TARGET_FILE:picoui_sim>" "-DEXPECTED_SIZES=${screen_sizes}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/test_sizes.cmake")
set_tests_properties(simulator_sizes PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy" TIMEOUT 30)
