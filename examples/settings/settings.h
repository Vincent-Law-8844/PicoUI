#pragma once

#include "lvgl.h"

typedef enum {
    SETTINGS_HOME,
    SETTINGS_WIFI,
    SETTINGS_BLUETOOTH,
    SETTINGS_THEME,
    SETTINGS_STATUS,
    SETTINGS_QUICK,
    SETTINGS_DISPLAY,
    SETTINGS_CONTRAST,
    SETTINGS_SOUND,
    SETTINGS_ACTIVITY,
    SETTINGS_NOTIFICATIONS,
    SETTINGS_TRANSLATE,
    SETTINGS_SERVICES,
    SETTINGS_BATTERY,
    SETTINGS_STORAGE,
    SETTINGS_SENSORS,
    SETTINGS_DATE,
    SETTINGS_BACKUP,
    SETTINGS_SECURITY,
    SETTINGS_ACCESSIBILITY,
    SETTINGS_DEVELOPER,
    SETTINGS_UPDATE,
    SETTINGS_ABOUT,
    SETTINGS_PAGE_COUNT
} settings_page_t;

/* Demo state belongs to the returned object and is released with it. */
lv_obj_t *settings_create(lv_obj_t *parent, settings_page_t page);
const char *settings_page_name(settings_page_t page);
