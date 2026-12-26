#include "settings.h"
#include "contrast_eye.h"
#include "appearance.h"
#include "quick_settings.h"

#define VERSION "1.4.2"
#define OPTION_COUNT(a) (sizeof(a) / sizeof((a)[0]))

static const struct {
    const char *name, *title;
    pico_icon_t icon;
} pages[SETTINGS_PAGE_COUNT] = {
    [SETTINGS_HOME]      = {"home",      "Settings",        PICO_ICON_SYSTEM},
    [SETTINGS_WIFI]      = {"wifi",      "Wi-Fi",           PICO_ICON_WIFI},
    [SETTINGS_BLUETOOTH] = {"bluetooth", "Bluetooth",       PICO_ICON_BLUETOOTH},
    [SETTINGS_THEME]     = {"theme",     "Theme",           PICO_ICON_SUN},
    [SETTINGS_STATUS]    = {"status",    "Device status",   PICO_ICON_SHIELD},
    [SETTINGS_QUICK]     = {"quick",     "Quick settings",  PICO_ICON_SYSTEM},
    [SETTINGS_DISPLAY]   = {"display",   "Display",         PICO_ICON_DISPLAY},
    [SETTINGS_CONTRAST] = {"contrast", "Color contrast", PICO_ICON_EYE},
    [SETTINGS_SOUND] = {"sound", "Sound", PICO_ICON_SOUND},
    [SETTINGS_ACTIVITY] = {"activity", "Device activity", PICO_ICON_ACTIVITY},
    [SETTINGS_NOTIFICATIONS] = {"notifications", "Notifications", PICO_ICON_BELL},
    [SETTINGS_TRANSLATE] = {"translate", "Live Translate", PICO_ICON_LANGUAGE},
    [SETTINGS_SERVICES] = {"services", "Device services", PICO_ICON_SERVICES},
    [SETTINGS_BATTERY] = {"battery", "Battery", PICO_ICON_BATTERY},
    [SETTINGS_STORAGE] = {"storage", "Storage", PICO_ICON_STORAGE},
    [SETTINGS_SENSORS] = {"sensors", "Sensors", PICO_ICON_SENSOR},
    [SETTINGS_DATE] = {"date", "Date & time", PICO_ICON_CLOCK},
    [SETTINGS_BACKUP] = {"backup", "Accounts & backup", PICO_ICON_ACCOUNT},
    [SETTINGS_SECURITY] = {"security", "Security", PICO_ICON_SHIELD},
    [SETTINGS_ACCESSIBILITY] = {"accessibility", "Accessibility", PICO_ICON_ACCESS},
    [SETTINGS_DEVELOPER] = {"developer", "Developer options", PICO_ICON_CODE},
    [SETTINGS_UPDATE]    = {"update",    "Software update", PICO_ICON_UPDATE},
    [SETTINGS_ABOUT]     = {"about",     "About device",    PICO_ICON_INFO},
};

/* All values are local fixtures. No radio, filesystem or update APIs are used. */
enum { GUEST_NETWORK = 2 };
static const char *const networks[] = {"Pico Lab", "Workshop", "Guest"};
static const char *const devices[] = {"Desk speaker", "Mini keyboard"};
static const char *const timeouts[] = {"15 seconds", "30 seconds", "1 minute", "5 minutes"};

enum { ALERT_DND = 2 };
static const char *const alerts[] = {"All alerts", "Priority only", "Do not disturb"};
static const char *const zones[] = {"UTC", "UTC+1", "UTC+8", "UTC+9"};
static const char *const locks[] = {"Immediately", "After 30 seconds", "After 5 minutes"};
static const char *const rates[] = {"1 Hz", "5 Hz", "10 Hz", "50 Hz"};
static const char *const logs[] = {"Errors only", "Warnings", "Info", "Verbose"};
static const char *const delays[] = {"Short", "Medium", "Long"};

static const char *const contrast_names[] = {"Default", "Medium", "High"};

static const char *const targets[] = {"Chinese", "Japanese", "German"};
static const char *const sources[] = {"English", "Spanish", "French", "Italian", "Korean"};

typedef struct {
    lv_obj_t *root, *list, *level_label;
    pico_menu_style_t style;
    pico_palette_t palette;
    appearance_choice_t applied, draft;
    settings_page_t page;
    int32_t home_scroll, translate_scroll;
    bool translating, wifi_only, choosing, all_services;
    bool added[OPTION_COUNT(sources)], enabled[OPTION_COUNT(sources)];
    int target;
    size_t newest_source;
    lv_obj_t *new_source_row;
    bool nearby, finder, family;
    int contrast;
    bool backup, sync, reminder, copied;
    int brightness, timeout;
    bool wifi, bluetooth, sd, checked;
    int network, device, volume, alert, zone, lock, rate, log_level, delay;
    bool touch_sounds, previews, saver, percentage, clock24, screen_lock;
    bool motion, reduce_motion, debug;
    bool rotate, torch, cast;
    int previous_alert;
} settings_t;

const char *settings_page_name(settings_page_t page)
{
    return (unsigned)page < SETTINGS_PAGE_COUNT ? pages[page].name : NULL;
}

static void render(settings_t *app, settings_page_t page);

static lv_obj_t *row(settings_t *app, lv_obj_t *group, pico_icon_t icon,
                     const char *title, const char *value)
{
    return pico_menu_row(group, &app->style, icon, title, value);
}

static lv_obj_t *text(lv_obj_t *parent, const char *str, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_label_set_text(label, str);
    return label;
}

static void go_home(lv_event_t *event)
{
    render(lv_event_get_user_data(event), SETTINGS_HOME);
}

static void open_detail(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    lv_obj_t *item = lv_event_get_current_target(event);
    app->home_scroll = lv_obj_get_scroll_y(app->list);
    render(app, (settings_page_t)(uintptr_t)lv_obj_get_user_data(item));
}

static void home(settings_t *app)
{
    char theme[40], brightness[24];
    lv_snprintf(theme, sizeof theme, "%s / %s", app->applied.dark ? "Dark" : "Light",
                appearance_color_name(app->applied.seed_rgb));
    lv_snprintf(brightness, sizeof brightness, "Brightness %d%%", app->brightness);
    char sound[32], date[32], sensor[32], logging[32], battery[32], access[32], notice[40];
    const char *lock_status[] = {"Lock immediately", "Lock after 30 sec", "Lock after 5 min"};
    lv_snprintf(logging, sizeof logging, "Serial log / %s", logs[app->log_level]);
    lv_snprintf(battery, sizeof battery, "%s%s", app->percentage ? "78% / " : "",
                app->saver ? "Saver on" : "12 h left");
    lv_snprintf(access, sizeof access, "%s motion%s%s", app->reduce_motion ? "Reduced" : "Standard",
                app->delay ? " / " : "", app->delay ? delays[app->delay] : "");
    lv_snprintf(notice, sizeof notice, "%s%s", alerts[app->alert], app->previews ? "" : " / Private");
    lv_snprintf(sound, sizeof sound, "Media volume %d%%%s", app->volume, app->touch_sounds ? "" : " / Quiet taps");
    lv_snprintf(date, sizeof date, "%s / %s", zones[app->zone], app->clock24 ? "24-hour" : "12-hour");
    lv_snprintf(sensor, sizeof sensor, "Motion at %s", rates[app->rate]);
    const char *summary[SETTINGS_PAGE_COUNT] = {
        [SETTINGS_WIFI] = app->wifi ? networks[app->network] : "Off",
        [SETTINGS_BLUETOOTH] = !app->bluetooth ? "Off" :
            (app->device < 0 ? "Not connected" : devices[app->device]),
        [SETTINGS_THEME] = theme,
        [SETTINGS_STATUS] = "System and alerts",
        [SETTINGS_QUICK] = "Device controls",
        [SETTINGS_DISPLAY] = brightness,
        [SETTINGS_CONTRAST] = contrast_names[app->contrast],
        [SETTINGS_SOUND] = sound,
        [SETTINGS_ACTIVITY] = "1 h 19 min today",
        [SETTINGS_NOTIFICATIONS] = notice,
        [SETTINGS_TRANSLATE] = app->translating ? targets[app->target] : "Off",
        [SETTINGS_SERVICES] = app->backup ? "Pico Lab / Backup on" : "Pico Lab / Backup off",
        [SETTINGS_BATTERY] = battery,
        [SETTINGS_STORAGE] = app->sd ? "6.4 MB of 16 MB used" : "SD card unmounted",
        [SETTINGS_SENSORS] = app->motion ? sensor : "Motion off",
        [SETTINGS_DATE] = date,
        [SETTINGS_BACKUP] = app->backup ? "Auto backup on" : "Auto backup off",
        [SETTINGS_SECURITY] = app->screen_lock ? lock_status[app->lock] : "Screen lock off",
        [SETTINGS_ACCESSIBILITY] = access,
        [SETTINGS_DEVELOPER] = app->debug ? logging : "Logging off",
        [SETTINGS_UPDATE] = app->checked ? "Up to date" : "PicoOS " VERSION,
        [SETTINGS_ABOUT] = "ESP32-P4",
    };
    lv_obj_t *group = NULL;
    for (int i = SETTINGS_WIFI; i < SETTINGS_PAGE_COUNT; ++i) {
        if (i == SETTINGS_WIFI || i == SETTINGS_THEME || i == SETTINGS_DISPLAY ||
            i == SETTINGS_ACTIVITY || i == SETTINGS_TRANSLATE ||
            i == SETTINGS_BATTERY || i == SETTINGS_DATE || i == SETTINGS_DEVELOPER)
            group = pico_menu_group(app->list);
        lv_obj_t *item = row(app, group, pages[i].icon, pages[i].title, summary[i]);
        lv_obj_set_user_data(item, (void *)(uintptr_t)i);
        pico_menu_on_click(item, open_detail, app);
    }
    if (app->home_scroll > 0) {
        lv_obj_update_layout(app->list);
        lv_obj_scroll_to_y(app->list, app->home_scroll, LV_ANIM_OFF);
    }
}

static void toggle_setting(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    bool *value = lv_obj_get_user_data(lv_event_get_current_target(event));
    *value = !*value;
    render(app, app->page);
}

static void select_connection(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    int index = lv_obj_get_index(lv_event_get_current_target(event));
    if (app->page == SETTINGS_WIFI) app->network = index;
    else app->device = app->device == index ? -1 : index;
    render(app, app->page);
}

static lv_obj_t *switch_row(settings_t *app, lv_obj_t *group, pico_icon_t icon,
                       const char *title, bool *value)
{
    lv_obj_t *item = row(app, group, icon, title, NULL);
    lv_obj_set_user_data(item, value);
    lv_obj_t *sw = pico_switch_with_palette(item, *value, app->style.colors);
    lv_obj_set_clickable(sw, false); /* The entire row toggles once. */
    lv_obj_set_size(sw, 46, 28);
    lv_obj_set_style_pad_ver(item, app->style.compact ? 12 : 16, 0);
    pico_menu_on_click(item, toggle_setting, app);
    return item;
}

static void radio_page(settings_t *app)
{
    bool wifi = app->page == SETTINGS_WIFI;
    bool enabled = wifi ? app->wifi : app->bluetooth;
    pico_icon_t icon = pages[app->page].icon;
    switch_row(app, pico_menu_group(app->list), icon, wifi ? "Use Wi-Fi" : "Use Bluetooth",
               wifi ? &app->wifi : &app->bluetooth);
    if (!enabled) return;

    lv_obj_t *caption = text(app->list, wifi ? "Available networks" : "Paired devices",
                             &lv_font_montserrat_14, app->palette.primary);
    lv_obj_set_style_pad_left(caption, 10, 0);
    lv_obj_t *group = pico_menu_group(app->list);
    int count = wifi ? sizeof networks / sizeof networks[0] : sizeof devices / sizeof devices[0];
    for (int i = 0; i < count; ++i) {
        bool active = i == (wifi ? app->network : app->device);
        bool offline = wifi && active && i == GUEST_NETWORK;
        const char *status = active ? (offline ? "No internet" : "Connected")
                                    : (wifi ? "Secured" : "Not connected");
        lv_obj_t *item = row(app, group, icon, wifi ? networks[i] : devices[i], status);
        if (offline) {
            lv_obj_t *subtitle = lv_obj_get_child(lv_obj_get_child(item, 1), 1);
            lv_obj_set_style_text_color(subtitle, lv_color_hex(app->palette.warning), 0);
        }
        if (active) pico_icon(item, PICO_ICON_CHECK, offline ? app->palette.warning : app->palette.primary);
        pico_menu_on_click(item, select_connection, app);
    }
}

static void change_level(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    lv_obj_t *slider = lv_event_get_current_target(event);
    int *level = lv_obj_get_user_data(slider);
    *level = lv_slider_get_value(slider);
    lv_label_set_text_fmt(app->level_label, "%d%%", *level);
}

static void next_timeout(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    app->timeout = (app->timeout + 1) % (sizeof timeouts / sizeof timeouts[0]);
    render(app, SETTINGS_DISPLAY);
}

static void level_row(settings_t *app, pico_icon_t icon, const char *title, int *level)
{
    lv_obj_t *group = pico_menu_group(app->list);
    lv_obj_t *item = row(app, group, icon, title, NULL);
    app->level_label = text(item, "", app->style.title, app->palette.primary);
    lv_label_set_text_fmt(app->level_label, "%d%%", *level);
    lv_obj_set_style_pad_bottom(item, 45, 0);
    lv_obj_set_style_pad_top(item, 16, 0);
    lv_obj_t *slider = pico_slider_with_palette(item, *level, app->style.colors);
    lv_obj_set_user_data(slider, level);
    lv_obj_set_ignore_layout(slider, true);
    lv_obj_set_width(slider, lv_pct(96));
    lv_obj_align(slider, LV_ALIGN_BOTTOM_MID, 0, 25);
    lv_obj_add_event_cb(slider, change_level, LV_EVENT_VALUE_CHANGED, app);

}

static void display_page(settings_t *app)
{
    level_row(app, PICO_ICON_SUN, "Brightness", &app->brightness);
    lv_obj_t *group = pico_menu_group(app->list);
    lv_obj_t *item = row(app, group, PICO_ICON_CLOCK, "Screen timeout", timeouts[app->timeout]);
    pico_icon(item, PICO_ICON_UPDATE, app->palette.muted);
    pico_menu_on_click(item, next_timeout, app);
    char resolution[32];
    lv_display_t *display = lv_obj_get_display(app->root);
    lv_snprintf(resolution, sizeof resolution, "%d x %d px",
                (int)lv_display_get_horizontal_resolution(display),
                (int)lv_display_get_vertical_resolution(display));
    row(app, group, PICO_ICON_DISPLAY, "Resolution", resolution);
    row(app, group, PICO_ICON_SYSTEM, "Color format", "RGB565");
}

static void select_option(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    lv_obj_t *item = lv_event_get_current_target(event);
    int *value = lv_obj_get_user_data(item);
    *value = lv_obj_get_index(item);
    if (value == &app->alert && app->alert != ALERT_DND) app->previous_alert = app->alert;
    render(app, app->page);
}

static void options(settings_t *app, const char *caption, const char *const *names,
                    size_t count, int *value)
{
    lv_obj_t *heading = text(app->list, caption, &lv_font_montserrat_14, app->palette.primary);
    lv_obj_set_style_pad_left(heading, 10, 0);
    lv_obj_t *group = pico_menu_group(app->list);
    for (size_t i = 0; i < count; ++i) {
        lv_obj_t *item = row(app, group, pages[app->page].icon, names[i], NULL);
        if ((int)i == *value) pico_icon(item, PICO_ICON_CHECK, app->palette.primary);
        lv_obj_set_user_data(item, value);
        pico_menu_on_click(item, select_option, app);
    }
}

static void battery_page(settings_t *app)
{
    lv_obj_t *group = pico_menu_group(app->list);
    lv_obj_t *item = row(app, group, PICO_ICON_BATTERY, "78%",
                         app->saver ? "About 16 h left" : "About 12 h left");
    lv_obj_set_style_pad_bottom(item, 38, 0);
    lv_obj_t *bar = pico_progress_with_palette(item, 78, app->style.colors);
    lv_obj_set_ignore_layout(bar, true);
    lv_obj_set_size(bar, lv_pct(100), 12);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, 23);
    group = pico_menu_group(app->list);
    switch_row(app, group, PICO_ICON_BATTERY, "Battery saver", &app->saver);
    switch_row(app, group, PICO_ICON_DISPLAY, "Show percent", &app->percentage);
}

static void toggle_sd(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    app->sd = !app->sd;
    render(app, SETTINGS_STORAGE);
}

static void storage_page(settings_t *app)
{
    lv_obj_t *summary = lv_obj_create(app->list);
    lv_obj_remove_style_all(summary);
    lv_obj_set_size(summary, lv_pct(100), 76);
    lv_obj_set_scrollable(summary, false);
    lv_obj_set_style_pad_hor(summary, 8, 0);
    lv_obj_t *used = text(summary, "6.4", &lv_font_montserrat_40, app->palette.text);
    lv_obj_t *units = text(summary, "MB used", app->style.subtitle, app->palette.text);
    lv_obj_align_to(units, used, LV_ALIGN_OUT_RIGHT_BOTTOM, 6, -6);
    lv_obj_align(text(summary, "16 MB total", app->style.subtitle, app->palette.muted),
                 LV_ALIGN_TOP_RIGHT, 0, lv_font_get_line_height(&lv_font_montserrat_40) -
                 lv_font_get_line_height(app->style.subtitle) - 6);
    lv_obj_t *bar = pico_progress_with_palette(summary, 40, app->style.colors);
    lv_obj_set_size(bar, lv_pct(100), 20);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_t *group = pico_menu_group(app->list);
    row(app, group, PICO_ICON_CHIP, "Internal flash", "LittleFS / 9.6 MB free");
    lv_obj_t *item = row(app, group, PICO_ICON_SD, "SD card",
                         app->sd ? "32 GB / FAT32" : "Unmounted");
    text(item, app->sd ? "Eject" : "Mount", app->style.subtitle, app->palette.primary);
    pico_menu_on_click(item, toggle_sd, app);

    group = pico_menu_group(app->list);
    item = row(app, group, PICO_ICON_SYSTEM, "System", NULL);
    text(item, "4.8 MB", app->style.subtitle, app->palette.muted);
    item = row(app, group, PICO_ICON_FOLDER, "Files", NULL);
    text(item, "1.6 MB", app->style.subtitle, app->palette.muted);
}

static void check_update(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    app->checked = true;
    render(app, SETTINGS_UPDATE);
}

static void update_page(settings_t *app)
{
    lv_obj_t *item = row(app, pico_menu_group(app->list), PICO_ICON_CHECK,
                         "Up to date", app->checked ? "Checked just now" : "Checked today");
    lv_obj_set_style_pad_ver(item, 21, 0);
    lv_obj_t *icon = lv_obj_get_child(item, 0);
    lv_obj_set_style_image_recolor(icon, lv_color_hex(app->palette.success), 0);
    lv_obj_t *group = pico_menu_group(app->list);
    row(app, group, PICO_ICON_SYSTEM, "System version", "PicoOS " VERSION);
    row(app, group, PICO_ICON_SHIELD, "Security patch", "November 1, 2026");
    item = row(app, group, PICO_ICON_UPDATE, app->checked ? "Check again" : "Check for updates", NULL);
    pico_menu_on_click(item, check_update, app);
}

static void about_page(settings_t *app)
{
    lv_obj_t *group = pico_menu_group(app->list);
    row(app, group, PICO_ICON_CHIP, "Processor", "ESP32-P4");
    row(app, group, PICO_ICON_MEMORY, "PSRAM", "32 MB");
    row(app, group, PICO_ICON_STORAGE, "Internal flash", "16 MB");
    group = pico_menu_group(app->list);
    row(app, group, PICO_ICON_SYSTEM, "System version", "PicoOS " VERSION);
    row(app, group, PICO_ICON_INFO, "Graphics library", "LVGL 9.6.0");
}

/* Non-interactive content lets the enclosing row handle taps and swipes. */
static lv_obj_t *box(lv_obj_t *parent, int width, int height, int radius, uint32_t color)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, width, height);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_clickable(obj, false);
    if (color) {
        lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
        lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(obj, radius, 0);
    }
    return obj;
}

static lv_obj_t *columns(settings_t *app, int height)
{
    lv_obj_t *line = box(app->list, lv_pct(100), height, 0, 0);
    lv_obj_set_flex_flow(line, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(line, app->style.compact ? 6 : 10, 0);
    return line;
}

static void select_contrast(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    app->contrast = lv_obj_get_index(lv_event_get_current_target(event));
    render(app, SETTINGS_CONTRAST);
}

static uint32_t mix(uint32_t foreground, uint32_t background, uint8_t amount)
{
    return lv_color_to_int(lv_color_mix(lv_color_hex(foreground), lv_color_hex(background), amount));
}

static void contrast_page(settings_t *app)
{
    /* Adjust only the preview. The surrounding page uses the applied palette. */
    const pico_palette_t *p = &app->palette;
    int level = app->contrast;
    uint32_t paper = app->applied.dark ? 0 : 0xffffff;
    uint32_t ink = app->applied.dark ? 0xffffff : 0;
    uint32_t surface = level == 0 ? p->tonal : level == 1 ? p->surface : mix(paper, p->surface, 180);
    uint32_t title = level == 2 ? ink : p->text;
    uint32_t body = mix(p->text, p->muted, level * 127);
    uint32_t accent = mix(ink, p->primary, level * 72);
    bool small = app->style.compact;
    lv_obj_t *hint = text(app->list, "Choose a contrast level for the text, icons and button in this preview.",
                          app->style.subtitle, p->muted);
    lv_obj_set_width(hint, lv_pct(100));
    lv_obj_set_style_pad_hor(hint, 8, 0);
    lv_obj_set_style_text_line_space(hint, 3, 0);

    lv_obj_t *frame = box(app->list, lv_pct(100), 148, 20, p->panel);
    lv_obj_t *sample = box(frame, lv_pct(92), 124, 14, surface);
    lv_obj_center(sample);
    lv_obj_align(pico_icon(sample, PICO_ICON_BLUETOOTH, accent), LV_ALIGN_TOP_LEFT, 12, 16);
    lv_obj_align(text(sample, "Desk speaker", app->style.title, title), LV_ALIGN_TOP_LEFT, 46, 14);
    lv_obj_align(text(sample, "Connected", app->style.subtitle, body), LV_ALIGN_TOP_LEFT, 46, 38);
    lv_obj_align(pico_icon(sample, PICO_ICON_BATTERY, body), LV_ALIGN_BOTTOM_LEFT, 12, -19);
    lv_obj_align(text(sample, "78%", app->style.subtitle, body), LV_ALIGN_LEFT_MID, 40, 31);
    lv_obj_t *button = box(sample, small ? 104 : 118, 36, 18, accent);
    lv_obj_align(button, LV_ALIGN_BOTTOM_RIGHT, -14, -13);
    lv_obj_center(text(button, "Disconnect", &lv_font_montserrat_14, p->on_primary));

    lv_obj_t *choices = columns(app, small ? 98 : 116);
    for (int i = 0; i < 3; ++i) {
        bool selected = i == level;
        lv_obj_t *cell = box(choices, 0, lv_pct(100), 0, 0);
        lv_obj_set_flex_grow(cell, 1);
        pico_menu_on_click(cell, select_contrast, app);
        lv_obj_t *tile = box(cell, lv_pct(100), small ? 70 : 86, 20, p->panel);
        lv_obj_t *eye = lv_image_create(tile);
        lv_image_set_src(eye, &contrast_eye);
        lv_obj_set_style_image_recolor(eye, lv_color_hex(mix(p->primary, p->panel, 128 + i * 63)), 0);
        lv_obj_set_style_image_recolor_opa(eye, LV_OPA_COVER, 0);
        lv_obj_set_clickable(eye, false);
        if (small) lv_image_set_scale(eye, 205);
        lv_obj_center(eye);
        if (selected) {
            lv_obj_set_style_border_color(tile, lv_color_hex(p->primary), 0);
            lv_obj_set_style_border_width(tile, 2, 0);
            lv_obj_align(pico_icon(tile, PICO_ICON_CHECK, p->primary),
                         LV_ALIGN_BOTTOM_RIGHT, -3, -3);
        }
        lv_obj_align(text(cell, contrast_names[i], app->style.subtitle,
                          selected ? p->primary : p->text), LV_ALIGN_BOTTOM_MID, 0, -3);
    }
}

static void activity_page(settings_t *app)
{
    lv_obj_t *chart = box(app->list, lv_pct(100), 166, 20, app->palette.panel);
    const struct { int start, end; uint32_t color; } segments[] = {
        {1, 166, app->palette.primary}, {169, 255, app->palette.outline},
        {258, 298, app->palette.on_tonal}, {301, 358, app->palette.muted}
    };
    for (size_t i = 0; i < OPTION_COUNT(segments); ++i) {
        lv_obj_t *arc = lv_arc_create(chart);
        lv_obj_remove_style_all(arc);
        lv_obj_set_clickable(arc, false);
        lv_obj_set_scrollable(arc, false);
        lv_obj_set_size(arc, 142, 142);
        lv_obj_center(arc);
        lv_arc_set_rotation(arc, 270);
        lv_arc_set_bg_angles(arc, segments[i].start, segments[i].end);
        lv_obj_set_style_arc_width(arc, 15, 0);
        lv_obj_set_style_arc_width(arc, 0, LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(arc, lv_color_hex(segments[i].color), 0);
        lv_obj_set_style_arc_rounded(arc, false, 0);
    }
    lv_obj_align(text(chart, "Today", app->style.subtitle, app->palette.muted), LV_ALIGN_CENTER, 0, -13);
    lv_obj_align(text(chart, "1 h 19 min", &lv_font_montserrat_16, app->palette.text), LV_ALIGN_CENTER, 0, 11);

    lv_obj_t *pair = columns(app, 86);
    for (int i = 0; i < 2; ++i) {
        lv_obj_t *stat = box(pair, 0, lv_pct(100), 18, app->palette.panel);
        lv_obj_set_flex_grow(stat, 1);
        int x = app->style.compact ? 10 : 14;
        lv_obj_align(text(stat, i ? "37" : "11", &lv_font_montserrat_32, app->palette.text),
                     LV_ALIGN_TOP_LEFT, x, 9);
        lv_obj_align(text(stat, i ? "Notifications" : "Unlocks", app->style.subtitle, app->palette.muted),
                     LV_ALIGN_BOTTOM_LEFT, x, -13);
    }
    switch_row(app, pico_menu_group(app->list), PICO_ICON_CLOCK, "Break reminder", &app->reminder);
}

static void copy_settings(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    app->copied = true;
    render(app, SETTINGS_BACKUP);
}

static lv_obj_t *section(settings_t *app, const char *title)
{
    lv_obj_t *heading = text(app->list, title, &lv_font_montserrat_14, app->palette.primary);
    lv_obj_set_style_pad_left(heading, 10, 0);
    lv_obj_set_style_pad_top(heading, 5, 0);
    return pico_menu_group(app->list);
}

static void backup_page(settings_t *app)
{
    lv_obj_t *group = section(app, "Accounts");
    row(app, group, PICO_ICON_ACCOUNT, "Demo profile", "Pico Lab");
    switch_row(app, group, PICO_ICON_UPDATE, "Sync settings", &app->sync);
    group = section(app, "Back up or copy data");
    switch_row(app, group, PICO_ICON_STORAGE, "Auto backup", &app->backup);
    lv_obj_t *item = row(app, group, PICO_ICON_FOLDER, "Copy settings",
                         app->copied ? "Demo copy saved" : "Save a local demo copy");
    if (app->copied) pico_icon(item, PICO_ICON_CHECK, app->palette.primary);
    pico_menu_on_click(item, copy_settings, app);
}

static lv_obj_t *action(settings_t *app, lv_obj_t *parent, const char *label,
                        bool filled, lv_event_cb_t callback)
{
    lv_obj_t *btn = box(parent, LV_SIZE_CONTENT, 44, 22, filled ? app->palette.primary : 0);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(btn, filled ? 14 : 12, 0);
    lv_obj_set_style_pad_column(btn, 5, 0);
    lv_obj_set_style_radius(btn, 22, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(filled ? app->palette.on_tonal : app->palette.tonal),
                              LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_STATE_PRESSED);
    if (filled) pico_icon(btn, PICO_ICON_PLUS, app->palette.on_primary);
    text(btn, label, app->style.subtitle, filled ? app->palette.on_primary : app->palette.primary);
    pico_menu_on_click(btn, callback, app);
    return btn;
}

static void next_target(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    app->target = (app->target + 1) % OPTION_COUNT(targets);
    render(app, SETTINGS_TRANSLATE);
}

static void open_languages(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    app->translate_scroll = lv_obj_get_scroll_y(app->list);
    app->choosing = true;
    render(app, SETTINGS_TRANSLATE);
    lv_obj_scroll_to_y(app->list, 0, LV_ANIM_OFF);
}

static void close_languages(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    app->choosing = false;
    render(app, SETTINGS_TRANSLATE);
    lv_obj_update_layout(app->list);
    lv_obj_scroll_to_y(app->list, app->translate_scroll, LV_ANIM_OFF);
    if (app->newest_source) {
        lv_obj_scroll_to_view(app->new_source_row, LV_ANIM_OFF);
        app->new_source_row = NULL;
        app->newest_source = 0;
    }
}

static void add_language(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    size_t i = (uintptr_t)lv_obj_get_user_data(lv_event_get_current_target(event));
    app->newest_source = i;
    app->added[i] = app->enabled[i] = true;
    close_languages(event);
}

static void translate_page(settings_t *app)
{
    if (app->choosing) {
        lv_obj_t *group = section(app, "Available languages");
        for (size_t i = 0; i < OPTION_COUNT(sources); ++i) {
            if (app->added[i]) continue;
            lv_obj_t *item = row(app, group, PICO_ICON_LANGUAGE, sources[i], NULL);
            pico_icon(item, PICO_ICON_PLUS, app->palette.primary);
            lv_obj_set_user_data(item, (void *)(uintptr_t)i);
            pico_menu_on_click(item, add_language, app);
        }
        action(app, app->list, "Cancel", false, close_languages);
        return;
    }
    lv_obj_set_style_pad_row(app->list, 10, 0);
    lv_obj_t *group = pico_menu_group(app->list);
    lv_obj_set_style_radius(group, LV_RADIUS_CIRCLE, 0);
    lv_obj_t *master = switch_row(app, group, PICO_ICON_LANGUAGE,
                                  app->style.compact ? "Translate" : "Use Live Translate", &app->translating);
    lv_obj_set_style_bg_color(master, lv_color_hex(app->translating ? app->palette.tonal : app->palette.panel), 0);
    lv_obj_set_style_radius(master, LV_RADIUS_CIRCLE, 0);
    group = pico_menu_group(app->list);
    lv_obj_t *downloads = switch_row(app, group, PICO_ICON_WIFI,
                                     app->style.compact ? "Downloads\nWi-Fi only" : "Wi-Fi downloads only",
                                     &app->wifi_only);
    lv_obj_set_style_text_font(lv_obj_get_child(lv_obj_get_child(downloads, 1), 0),
                               &lv_font_montserrat_14, 0);
    lv_obj_t *item = row(app, group, PICO_ICON_UPDATE, "Target language", targets[app->target]);
    pico_icon(item, PICO_ICON_ARROW, app->palette.muted);
    pico_menu_on_click(item, next_target, app);

    group = section(app, "Source languages");
    bool available = false;
    for (size_t i = 0; i < OPTION_COUNT(sources); ++i) {
        if (!app->added[i]) {
            available = true;
            continue;
        }
        item = switch_row(app, group, PICO_ICON_LANGUAGE, sources[i], &app->enabled[i]);
        if (app->newest_source == i && i != 0) app->new_source_row = item;
    }
    if (available) action(app, app->list, "Add language", true, open_languages);
}

static void select_tab(lv_event_t *event)
{
    settings_t *app = lv_event_get_user_data(event);
    bool all = lv_obj_get_index(lv_event_get_current_target(event)) == 1;
    if (app->all_services == all) return;
    app->all_services = all;
    render(app, SETTINGS_SERVICES);
}

static void service_tabs(settings_t *app)
{
    lv_obj_t *tabs = columns(app, 40);
    lv_obj_set_style_pad_column(tabs, 6, 0);
    for (int i = 0; i < 2; ++i) {
        bool active = app->all_services == i;
        lv_obj_t *tab = box(tabs, 0, lv_pct(100), 13, active ? app->palette.primary : app->palette.panel);
        lv_obj_set_flex_grow(tab, 1);
        lv_obj_set_style_bg_color(tab, lv_color_hex(active ? app->palette.on_tonal : app->palette.tonal),
                                  LV_STATE_PRESSED);
        lv_obj_center(text(tab, i ? "All services" : "Recommended", app->style.subtitle,
                           active ? app->palette.on_primary : app->palette.text));
        pico_menu_on_click(tab, select_tab, app);
    }
}

static void service_action(settings_t *app, lv_obj_t *card, bool *value, const char *enable)
{
    lv_obj_t *btn = action(app, card, *value ? "Turn off" : enable, false, toggle_setting);
    lv_obj_set_user_data(btn, value);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_RIGHT, -2, -1);
}

static void services_page(settings_t *app)
{
    bool small = app->style.compact;
    struct {
        pico_icon_t icon;
        const char *name, *description, *status;
        bool *enabled;
    } services[] = {
        {PICO_ICON_BLUETOOTH, "Nearby", "Share files with devices nearby.", "Sharing is on.", &app->nearby},
        {PICO_ICON_SENSOR, "Finder", "Locate a lost device.", "Finder is on.", &app->finder},
        {PICO_ICON_ACCOUNT, "Family", "Share a family library.", "Library shared.", &app->family},
        {PICO_ICON_UPDATE, "Sync", "Sync device settings.", "Settings synced.", &app->sync},
    };
    lv_obj_set_style_pad_row(app->list, 10, 0);
    lv_obj_t *profile = box(app->list, lv_pct(100), 36, 0, 0);
    lv_obj_align(pico_icon(profile, PICO_ICON_ACCOUNT, app->palette.muted), LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_align(text(profile, "Pico Lab", app->style.title, app->palette.text), LV_ALIGN_LEFT_MID, 42, 0);
    service_tabs(app);
    if (app->all_services) {
        lv_obj_t *group = section(app, "Backup and sync");
        switch_row(app, group, PICO_ICON_STORAGE, "Auto backup", &app->backup);
        switch_row(app, group, PICO_ICON_UPDATE, "Sync settings", &app->sync);
        group = section(app, "Other services");
        for (size_t i = 0; i < OPTION_COUNT(services) - 1; ++i)
            switch_row(app, group, services[i].icon, services[i].name, services[i].enabled);
        return;
    }
    lv_obj_t *backup = box(app->list, lv_pct(100), 124, 20, app->palette.panel);
    lv_obj_align(pico_icon(backup, PICO_ICON_STORAGE, app->palette.text), LV_ALIGN_TOP_LEFT, 12, 11);
    lv_obj_align(text(backup, app->backup ? "Backup is on" : "Backup is off", app->style.title,
                      app->palette.text), LV_ALIGN_TOP_LEFT, 44, 14);
    lv_obj_t *bar = pico_progress_with_palette(backup, 24, app->style.colors);
    lv_obj_set_size(bar, lv_pct(90), 8);
    lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 44);
    lv_obj_set_style_bg_color(bar, lv_color_hex(app->palette.surface), 0);
    lv_obj_align(text(backup, "3.6 GB of 15 GB used", app->style.subtitle, app->palette.muted),
                 LV_ALIGN_TOP_LEFT, 14, 62);
    service_action(app, backup, &app->backup, "Turn on");

    lv_obj_t *pair = NULL;
    for (size_t i = 0; i < OPTION_COUNT(services); ++i) {
        if (i % 2 == 0) pair = columns(app, small ? 152 : 146);
        lv_obj_t *card = box(pair, 0, lv_pct(100), 18, app->palette.panel);
        lv_obj_set_flex_grow(card, 1);
        int inset = small ? 9 : 12;
        lv_obj_align(pico_icon(card, services[i].icon, app->palette.text), LV_ALIGN_TOP_LEFT, inset, 12);
        lv_obj_align(text(card, services[i].name, small ? &lv_font_montserrat_14 : app->style.title,
                          app->palette.text), LV_ALIGN_TOP_LEFT, inset + 28, 15);
        lv_obj_t *desc = text(card, *services[i].enabled ? services[i].status : services[i].description,
                              app->style.subtitle, app->palette.muted);
        lv_obj_set_width(desc, lv_pct(84));
        lv_obj_align(desc, LV_ALIGN_TOP_LEFT, inset, 43);
        service_action(app, card, services[i].enabled, "Set up");
    }
}

/* Bind shortcuts to the same values that the detail pages edit. */
static bool *quick_value(settings_t *app, quick_id_t id)
{
    switch (id) {
        case QUICK_WIFI: return &app->wifi;
        case QUICK_BLUETOOTH: return &app->bluetooth;
        case QUICK_SAVER: return &app->saver;
        case QUICK_MOTION: return &app->motion;
        case QUICK_SYNC: return &app->sync;
        case QUICK_ROTATE: return &app->rotate;
        case QUICK_TORCH: return &app->torch;
        case QUICK_CAST: return &app->cast;
        default: return NULL; /* Focus uses the multi-valued alert mode. */
    }
}

static void toggle_quick(void *context, quick_id_t id)
{
    settings_t *app = context;
    if (id == QUICK_FOCUS) {
        app->alert = app->alert == ALERT_DND ? app->previous_alert : ALERT_DND;
    } else {
        bool *value = quick_value(app, id);
        if (!value) return;
        *value = !*value;
    }
    render(app, SETTINGS_QUICK);
}

static void quick_page(settings_t *app)
{
    bool states[QUICK_COUNT] = { [QUICK_FOCUS] = app->alert == ALERT_DND };
    for (int id = 0; id < QUICK_COUNT; ++id) {
        bool *value = quick_value(app, id);
        if (value) states[id] = *value;
    }
    quick_settings_page(app->list, &app->style, states, toggle_quick, app);
}

static void change_appearance(void *context, appearance_choice_t choice, bool apply)
{
    settings_t *app = context;
    app->draft = choice;
    if (apply) {
        app->applied = choice;
        app->palette = pico_theme_make(choice.seed_rgb, choice.dark);
    }
    render(app, SETTINGS_THEME);
}

static void render(settings_t *app, settings_page_t page)
{
    bool repeat = app->list && app->page == page;
    int32_t scroll = repeat ? lv_obj_get_scroll_y(app->list) : 0;
    if (!repeat) app->draft = app->applied;
    app->list = app->level_label = app->new_source_row = NULL;
    lv_obj_clean(app->root);
    app->page = page;
    pico_menu_style_t style = app->style;
    if (page == SETTINGS_DEVELOPER || page == SETTINGS_BACKUP)
        style.heading = style.compact ? &lv_font_montserrat_20 : &lv_font_montserrat_24;
    app->list = pico_menu_list(app->root, &style, app->choosing ? "Add language" : pages[page].title);
    if (page != SETTINGS_HOME) {
        lv_obj_set_style_pad_top(app->list, 10, 0);
        lv_obj_t *back = pico_menu_back(app->list, &app->style, app->choosing ? close_languages : go_home, app);
        lv_obj_move_to_index(back, 0);
    }
    switch (page) {
        case SETTINGS_HOME: home(app); break;
        case SETTINGS_WIFI:
        case SETTINGS_BLUETOOTH: radio_page(app); break;
        case SETTINGS_THEME:
            appearance_page(app->list, &app->style, app->draft, change_appearance, app);
            break;
        case SETTINGS_STATUS: status_page(app->list, &app->style); break;
        case SETTINGS_QUICK: quick_page(app); break;
        case SETTINGS_DISPLAY: display_page(app); break;
        case SETTINGS_CONTRAST: contrast_page(app); break;
        case SETTINGS_SOUND:
            level_row(app, PICO_ICON_SOUND, "Media volume", &app->volume);
            switch_row(app, pico_menu_group(app->list), PICO_ICON_BELL, "Touch sounds", &app->touch_sounds);
            break;
        case SETTINGS_ACTIVITY: activity_page(app); break;
        case SETTINGS_NOTIFICATIONS:
            switch_row(app, pico_menu_group(app->list), PICO_ICON_DISPLAY, "Show previews", &app->previews);
            options(app, "Alert mode", alerts, OPTION_COUNT(alerts), &app->alert);
            break;
        case SETTINGS_TRANSLATE: translate_page(app); break;
        case SETTINGS_SERVICES: services_page(app); break;
        case SETTINGS_BATTERY: battery_page(app); break;
        case SETTINGS_SENSORS:
            switch_row(app, pico_menu_group(app->list), PICO_ICON_SENSOR, "Motion sensor", &app->motion);
            if (app->motion) options(app, "Sample rate", rates, OPTION_COUNT(rates), &app->rate);
            break;
        case SETTINGS_DATE:
            switch_row(app, pico_menu_group(app->list), PICO_ICON_CLOCK, "24-hour clock", &app->clock24);
            options(app, "Time zone", zones, OPTION_COUNT(zones), &app->zone);
            break;
        case SETTINGS_BACKUP: backup_page(app); break;
        case SETTINGS_SECURITY:
            switch_row(app, pico_menu_group(app->list), PICO_ICON_SHIELD, "Screen lock", &app->screen_lock);
            if (app->screen_lock) options(app, "Lock after sleep", locks, OPTION_COUNT(locks), &app->lock);
            break;
        case SETTINGS_ACCESSIBILITY:
            switch_row(app, pico_menu_group(app->list), PICO_ICON_DISPLAY, "Reduce motion", &app->reduce_motion);
            options(app, "Touch and hold delay", delays, OPTION_COUNT(delays), &app->delay);
            break;
        case SETTINGS_DEVELOPER:
            switch_row(app, pico_menu_group(app->list), PICO_ICON_CODE, "Serial logging", &app->debug);
            if (app->debug) options(app, "Log level", logs, OPTION_COUNT(logs), &app->log_level);
            break;
        case SETTINGS_STORAGE: storage_page(app); break;
        case SETTINGS_UPDATE: update_page(app); break;
        case SETTINGS_ABOUT: about_page(app); break;
        default: break;
    }
    if (scroll > 0) {
        lv_obj_update_layout(app->list);
        lv_obj_scroll_to_y(app->list, scroll, LV_ANIM_OFF);
    }
}

static void release_settings(lv_event_t *event)
{
    lv_free(lv_event_get_user_data(event));
}

lv_obj_t *settings_create(lv_obj_t *parent, settings_page_t page)
{
    if (!settings_page_name(page)) return NULL;
    settings_t *app = lv_malloc_zeroed(sizeof *app);
    if (!app) return NULL;
    app->root = lv_obj_create(parent);
    lv_obj_remove_style_all(app->root);
    lv_obj_set_size(app->root, lv_pct(100), lv_pct(100));
    lv_obj_set_scrollable(app->root, false);
    lv_obj_add_event_cb(app->root, release_settings, LV_EVENT_DELETE, app);
    lv_obj_update_layout(app->root);
    bool small = lv_obj_get_width(app->root) < 320;
    app->applied = (appearance_choice_t){.seed_rgb = PICO_THEME_DEFAULT_SEED, .dark = true};
    app->palette = pico_theme_make(app->applied.seed_rgb, app->applied.dark);
    app->style = (pico_menu_style_t){
        .colors = &app->palette, .compact = small,
        .heading = small ? &lv_font_montserrat_24 : &lv_font_montserrat_32,
        .title = &lv_font_montserrat_16,
        .subtitle = small ? &lv_font_montserrat_12 : &lv_font_montserrat_14,
    };
    app->translating = app->wifi_only = true;
    app->added[0] = app->enabled[0] = true;
    app->sync = app->backup = true;
    app->wifi = true;
    app->device = -1;
    app->brightness = 65;
    app->volume = 40;
    app->touch_sounds = app->previews = app->percentage = true;
    app->clock24 = app->screen_lock = app->motion = app->debug = true;
    app->rate = app->zone = app->log_level = 2;
    app->timeout = 1;
    app->sd = true;
    render(app, page);
    return app->root;
}
