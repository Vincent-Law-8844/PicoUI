#pragma once

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PICO_ICON_BACK,
    PICO_ICON_WIFI,
    PICO_ICON_BLUETOOTH,
    PICO_ICON_DISPLAY,
    PICO_ICON_STORAGE,
    PICO_ICON_UPDATE,
    PICO_ICON_INFO,
    PICO_ICON_CHIP,
    PICO_ICON_SD,
    PICO_ICON_FOLDER,
    PICO_ICON_CHECK,
    PICO_ICON_SUN,
    PICO_ICON_CLOCK,
    PICO_ICON_SYSTEM,
    PICO_ICON_MEMORY,
    PICO_ICON_SHIELD,
    PICO_ICON_ARROW,
    PICO_ICON_SOUND,
    PICO_ICON_BELL,
    PICO_ICON_BATTERY,
    PICO_ICON_SENSOR,
    PICO_ICON_ACCESS,
    PICO_ICON_CODE,
    PICO_ICON_EYE,
    PICO_ICON_ACTIVITY,
    PICO_ICON_ACCOUNT,
    PICO_ICON_PLUS,
    PICO_ICON_LANGUAGE,
    PICO_ICON_SERVICES,
    PICO_ICON_FOCUS,
    PICO_ICON_ROTATE,
    PICO_ICON_TORCH,
    PICO_ICON_CAST,
    PICO_ICON_SYNC,
    PICO_ICON_COUNT
} pico_icon_t;

/* Creates a non-interactive 24 x 24 LVGL image. rgb is 0xRRGGBB. */
lv_obj_t *pico_icon(lv_obj_t *parent, pico_icon_t icon, uint32_t rgb);

#ifdef __cplusplus
}
#endif
