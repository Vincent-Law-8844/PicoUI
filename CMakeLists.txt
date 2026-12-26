cmake_minimum_required(VERSION 3.24)
project(picoui VERSION 0.1.0 LANGUAGES C)
option(PICOUI_SIMULATOR "Build SDL2 desktop simulator" ${PROJECT_IS_TOP_LEVEL})

if(PICOUI_SIMULATOR)
    find_package(SDL2 CONFIG QUIET)
    if(NOT TARGET SDL2::SDL2)
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
        add_library(SDL2::SDL2 ALIAS PkgConfig::SDL2)
    endif()
endif()

if(NOT TARGET lvgl)
    if(NOT PICOUI_SIMULATOR)
        message(FATAL_ERROR "Supply an LVGL 9.6.0 target named lvgl from the parent project")
    endif()
    enable_language(CXX ASM)
    include(FetchContent)
    set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/simulator/lv_conf.h" CACHE PATH "")
    set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "")
    set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "")
    set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "")
    set(LV_FETCH_DEPENDENCIES OFF CACHE BOOL "")
    FetchContent_Declare(lvgl
        GIT_REPOSITORY https://github.com/lvgl/lvgl.git
        GIT_TAG v9.6.0
        GIT_SHALLOW TRUE
        GIT_SUBMODULES ""
        UPDATE_DISCONNECTED TRUE)
    FetchContent_MakeAvailable(lvgl)
    target_link_libraries(lvgl PUBLIC SDL2::SDL2)
endif()

add_library(picoui STATIC src/theme/palette.c src/components/controls.c
    src/components/icons.c src/patterns/menu.c)
target_include_directories(picoui PUBLIC include)
target_compile_features(picoui PUBLIC c_std_99)
target_link_libraries(picoui PUBLIC lvgl)

option(PICOUI_SETTINGS "Build the Settings example" ${PICOUI_SIMULATOR})
if(PICOUI_SETTINGS OR PICOUI_SIMULATOR)
    add_library(picoui_settings STATIC examples/settings/settings.c examples/settings/settings.h
        examples/settings/appearance.c examples/settings/appearance.h
        examples/settings/quick_settings.c examples/settings/quick_settings.h)
    target_include_directories(picoui_settings PUBLIC examples/settings)
    target_link_libraries(picoui_settings PUBLIC picoui)
endif()

if(PICOUI_SIMULATOR)
    add_library(showcase STATIC showcase/showcase.c showcase/pages/buttons.c
        showcase/pages/selection.c showcase/pages/levels.c)
    target_include_directories(showcase PUBLIC showcase)
    target_link_libraries(showcase PUBLIC picoui)
    add_subdirectory(simulator)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()
