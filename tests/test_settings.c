#include "sim_input.h"
#include "settings.h"
#include "picoui/picoui.h"

static lv_obj_t *label(const char *text)
{
    lv_obj_t *obj = find_widget(lv_screen_active(), &lv_label_class, text);
    if (!obj) fprintf(stderr, "Missing visible label: %s\n", text);
    CHECK(obj);
    return obj;
}

static lv_obj_t *control(const lv_obj_class_t *type)
{
    lv_obj_t *obj = find_widget(lv_screen_active(), type, NULL);
    CHECK(obj);
    return obj;
}

static void back(void)
{
    drag(30, 30, 28);
}

/* Unlike find_widget(), also search rows clipped by the scrolling viewport. */
static lv_obj_t *find_title(lv_obj_t *obj, const char *text)
{
    if (lv_obj_check_type(obj, &lv_label_class) && !strcmp(lv_label_get_text(obj), text))
        return obj;
    for (uint32_t i = 0; i < lv_obj_get_child_count(obj); ++i) {
        lv_obj_t *match = find_title(lv_obj_get_child(obj, i), text);
        if (match) return match;
    }
    return NULL;
}

static lv_obj_t *entry(const char *text)
{
    lv_obj_t *title = find_title(lv_screen_active(), text);
    if (!title) fprintf(stderr, "Missing menu item: %s\n", text);
    CHECK(title);
    lv_obj_t *row = title;
    while (row && !lv_obj_is_clickable(row)) row = lv_obj_get_parent(row);
    CHECK(row);
    lv_obj_scroll_to_view_recursive(row, LV_ANIM_OFF);
    advance(2);
    return label(text);
}

/* A drag must move the original list without opening a detail page. */
static int home_offset(void)
{
    lv_obj_t *heading = find_title(lv_screen_active(), "Settings");
    CHECK(heading && find_title(lv_screen_active(), "About device"));
    return lv_obj_get_scroll_y(lv_obj_get_parent(heading));
}

static void check_scroll(int width, int height)
{
    lv_area_t row, horizontal, before, after;
    lv_obj_get_coords(entry("Bluetooth"), &row);
    lv_obj_t *list = lv_obj_get_parent(label("Settings"));
    /* The thumb must be visible on the right even while the list is idle. */
    lv_obj_get_scrollbar_area(list, &horizontal, &before);
    CHECK(before.x1 > width / 2 && before.x2 < width && before.y2 > before.y1);
    int initial = home_offset();
    int y = (row.y1 + row.y2) / 2;
    drag_to(width / 2, y, width / 2, 24);
    advance(60);
    int scrolled = home_offset();
    CHECK(scrolled > initial);
    lv_obj_get_scrollbar_area(list, &horizontal, &after);
    CHECK(after.y1 > before.y1 && after.y2 < height);
    drag_to(width / 2, 48, width / 2, height - 24);
    advance(60);
    CHECK(home_offset() < scrolled);
}

static void check_wifi(void)
{
    tap(entry("Wi-Fi"));
    lv_obj_t *sw = control(&lv_switch_class);
    bool initial = lv_obj_has_state(sw, LV_STATE_CHECKED);
    tap(sw);
    /* The detail view may have rebuilt its widgets. */
    CHECK(lv_obj_has_state(control(&lv_switch_class), LV_STATE_CHECKED) != initial);
    back();
    CHECK(find_widget(lv_obj_get_parent(label("Wi-Fi")), &lv_label_class, initial ? "Off" : "Pico Lab"));
    tap(entry("Wi-Fi"));
    CHECK(lv_obj_has_state(control(&lv_switch_class), LV_STATE_CHECKED) != initial);
    back();
}

static void check_return(const char *page, int offset, const char *summary)
{
    back();
    CHECK(home_offset() == offset);
    CHECK(find_widget(lv_obj_get_parent(label(page)), &lv_label_class, summary));
}

static lv_obj_t *page_list(const char *name)
{
    lv_obj_t *heading = find_title(lv_screen_active(), name);
    CHECK(heading);
    return lv_obj_get_parent(heading);
}

static uint32_t background(lv_obj_t *obj)
{
    return lv_color_to_int(lv_obj_get_style_bg_color(obj, LV_PART_MAIN));
}

static void check_status(const pico_palette_t *palette)
{
    tap(entry("Device status"));
    CHECK(background(page_list("Device status")) == palette->surface);
    const char *titles[] = {"Up to date", "Report ready", "No internet", "Backup failed"};
    uint32_t tones[] = {palette->success, palette->info, palette->warning, palette->error};
    for (size_t i = 0; i < sizeof tones / sizeof tones[0]; ++i) {
        lv_obj_t *title = find_title(lv_screen_active(), titles[i]);
        CHECK(title && lv_color_to_int(lv_obj_get_style_text_color(title, LV_PART_MAIN)) == tones[i]);
    }
    back();
}

/* Read the seed from the fourth swatch itself so the test can follow palette tuning. */
static pico_palette_t draft_light_red(void)
{
    tap(entry("Light"));
    lv_obj_t *row = lv_obj_get_sibling(page_list("Accent color"), 1);
    CHECK(row && lv_obj_get_child_count(row) >= 4);
    lv_obj_t *hit = lv_obj_get_child(row, 3);
    lv_obj_t *ring = lv_obj_get_child(hit, 0);
    CHECK(ring && lv_obj_get_child_count(ring));
    uint32_t seed = background(lv_obj_get_child(ring, 0));
    lv_obj_scroll_to_view_recursive(hit, LV_ANIM_OFF);
    advance(2);
    tap(hit);
    label("Red");
    CHECK(background(page_list("Theme")) == pico_dark.surface);
    CHECK(background(lv_obj_get_parent(entry("Light"))) == pico_dark.primary);
    return pico_theme_make(seed, false);
}

static void check_theme(void)
{
    check_status(&pico_dark);
    lv_obj_t *item = entry("Theme");
    int offset = home_offset();
    tap(item);
    draft_light_red();
    lv_obj_scroll_to_y(page_list("Theme"), 0, LV_ANIM_OFF);
    advance(2);
    check_return("Theme", offset, "Dark / Teal");
    CHECK(background(page_list("Settings")) == pico_dark.surface);

    tap(entry("Theme"));
    CHECK(find_title(lv_screen_active(), "Teal"));
    CHECK(background(lv_obj_get_parent(entry("Dark"))) == pico_dark.primary);
    pico_palette_t applied = draft_light_red();
    tap(entry("Apply"));
    CHECK(background(page_list("Theme")) == applied.surface);
    lv_obj_scroll_to_y(page_list("Theme"), 0, LV_ANIM_OFF);
    advance(2);
    check_return("Theme", offset, "Light / Red");
    CHECK(background(page_list("Settings")) == applied.surface);

    check_status(&applied);
    tap(entry("Theme"));
    CHECK(find_title(lv_screen_active(), "Red"));
    CHECK(background(lv_obj_get_parent(entry("Light"))) == applied.primary);
    tap(entry("Reset"));
    CHECK(find_title(lv_screen_active(), "Teal"));
    lv_obj_scroll_to_y(page_list("Theme"), 0, LV_ANIM_OFF);
    advance(2);
    check_return("Theme", offset, "Light / Red");
}

static void check_level(const char *page, const char *format)
{
    lv_obj_t *item = entry(page);
    int offset = home_offset();
    tap(item);
    if (!strcmp(page, "Display")) {
        char resolution[32];
        lv_obj_t *screen = lv_screen_active();
        snprintf(resolution, sizeof resolution, "%d x %d px",
                 (int)lv_obj_get_width(screen), (int)lv_obj_get_height(screen));
        CHECK(find_title(screen, resolution));
    }
    lv_area_t a;
    lv_obj_get_coords(control(&lv_slider_class), &a);
    int y = (a.y1 + a.y2) / 2;
    drag(a.x1 + 5, a.x2 - 5, y);
    int32_t high = lv_slider_get_value(control(&lv_slider_class));
    drag(a.x2 - 5, a.x1 + 5, y);
    int value = lv_slider_get_value(control(&lv_slider_class));
    CHECK(value < high);
    char summary[32];
    snprintf(summary, sizeof summary, format, value);
    check_return(page, offset, summary);
}

static void check_choice(const char *page, const char *option, const char *summary)
{
    lv_obj_t *item = entry(page);
    int offset = home_offset();
    tap(item);
    tap(entry(option));
    check_return(page, offset, summary);
}

static void check_activity(void)
{
    tap(entry("Device activity"));
    lv_area_t unlocks, notifications, left, right;
    lv_obj_get_coords(label("Unlocks"), &unlocks);
    lv_obj_get_coords(label("Notifications"), &notifications);
    lv_obj_get_coords(label("11"), &left);
    lv_obj_get_coords(label("37"), &right);
    CHECK(left.y1 == right.y1 && left.x2 < right.x1);
    CHECK(unlocks.y1 == notifications.y1 && unlocks.x2 < notifications.x1);
    CHECK(left.x2 < notifications.x1 && right.x1 > unlocks.x2);
    back();
}

static void check_translate(void)
{
    tap(entry("Live Translate"));
    CHECK(!find_title(lv_screen_active(), "Spanish"));
    lv_obj_t *add = lv_obj_get_parent(entry("Add language"));
    int width = lv_obj_get_width(lv_screen_active());
    CHECK(lv_obj_get_width(add) < width * 2 / 3 && lv_obj_get_x(add) < width / 4);
    tap(add);
    label("Available languages");
    tap(entry("Spanish"));
    label("Source languages");
    lv_obj_t *row = lv_obj_get_parent(lv_obj_get_parent(entry("Spanish")));
    lv_obj_t *sw = find_widget(row, &lv_switch_class, NULL);
    CHECK(sw && lv_obj_has_state(sw, LV_STATE_CHECKED));

    /* Adding a language scrolls to the bottom of the source list. */
    lv_obj_scroll_to_y(lv_obj_get_parent(find_title(lv_screen_active(), "Live Translate")), 0, LV_ANIM_OFF);
    advance(2);
    back();
}

static void check_services(void)
{
    tap(entry("Device services"));
    lv_area_t nearby, finder;
    lv_obj_get_coords(label("Nearby"), &nearby);
    lv_obj_get_coords(label("Finder"), &finder);
    CHECK(nearby.y1 == finder.y1 && nearby.x2 < finder.x1);
    tap(entry("Set up"));
    label("Sharing is on.");
    tap(entry("All services"));
    label("Backup and sync");
    label("Auto backup");
    CHECK(!find_title(lv_screen_active(), "Sharing is on."));
    tap(entry("Recommended"));
    label("Sharing is on.");
    back();
}

static void check_details(void)
{
    tap(entry("Bluetooth"));
    control(&lv_switch_class);
    back();

    check_level("Sound", "Media volume %d%%");
    check_choice("Notifications", "Priority only", "Priority only");
    check_choice("Battery", "Battery saver", "78% / Saver on");
    check_choice("Sensors", "50 Hz", "Motion at 50 Hz");
    check_choice("Date & time", "24-hour clock", "UTC+8 / 12-hour");
    check_choice("Security", "Screen lock", "Screen lock off");
    check_choice("Accessibility", "Reduce motion", "Reduced motion");
    check_choice("Developer options", "Serial logging", "Logging off");

    check_choice("Color contrast", "Medium", "Medium");
    check_choice("Color contrast", "Default", "Default");
    check_choice("Color contrast", "High", "High");
    check_activity();
    check_translate();
    check_services();

    tap(entry("Accounts & backup"));
    CHECK(find_title(lv_screen_active(), "Accounts"));
    CHECK(find_title(lv_screen_active(), "Back up or copy data"));
    back();

    tap(entry("Storage"));
    label("Internal flash");
    label("SD card");
    back();

    tap(entry("Software update"));
    label("Up to date");
    back();
}

int main(int argc, char **argv)
{
    CHECK(argc == 3);
    int width = atoi(argv[1]), height = atoi(argv[2]);
    lv_obj_t *screen = sim_init(width, height);
    settings_create(screen, SETTINGS_HOME);
    advance(24);

    check_scroll(width, height);
    check_wifi();
    check_theme();
    check_level("Display", "Brightness %d%%");
    if (height >= 480) check_details();

    lv_area_t before, after;
    lv_obj_t *about = entry("About device");
    CHECK(home_offset() > 0);
    lv_obj_get_coords(about, &before);
    tap(about);
    label("Processor");
    label("ESP32-P4");
    back();
    lv_obj_get_coords(label("About device"), &after);
    CHECK(abs(before.y1 - after.y1) <= 1);
    lv_deinit();
    return 0;
}
