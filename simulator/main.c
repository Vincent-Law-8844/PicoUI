#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include "lvgl.h"
#include "showcase.h"
#include "settings.h"
#include "pointer.h"

#define DEFAULT_SIZE "320x480"
static const char *const sizes[] = {
    "240x240", "480x480", "240x320", "320x240", DEFAULT_SIZE, "480x320", "480x800", "800x480"
};

static void list_sizes(FILE *out, const char *separator)
{
    for (size_t i = 0; i < sizeof sizes / sizeof sizes[0]; ++i)
        fprintf(out, "%s%s", i ? separator : "", sizes[i]);
    fputc('\n', out);
}

static void usage(FILE *out, const char *name)
{
    fprintf(out, "Usage: %s [--size WIDTHxHEIGHT] [--example settings|showcase] "
            "[--page NAME] [--snapshot FILE.bmp]\n"
            "       %s --list-sizes | --help\n"
            "Default: " DEFAULT_SIZE ", settings. Supported sizes: ", name, name);
    list_sizes(out, ", ");
    fputs("Settings pages: home, wifi, bluetooth, theme, status, quick, display, contrast,\n"
          "                sound, activity, notifications, translate, services, battery,\n"
          "                storage, sensors, date, backup, security, accessibility,\n"
          "                developer, update, about\n"
          "Showcase pages: buttons, selection, levels\n", out);
}

static int snapshot(lv_display_t *display, const char *file)
{
    lv_refr_now(display);
    SDL_Surface *frame = SDL_GetWindowSurface(lv_sdl_window_get_window(display));
    if (!frame || SDL_SaveBMP(frame, file) != 0) {
        fprintf(stderr, "Could not save snapshot: %s\n", SDL_GetError());
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *size = DEFAULT_SIZE;
    const char *file = NULL, *example = NULL, *page = NULL;
    for (int i = 1; i < argc; i++) {
        const char *key = argv[i];
        if (!strcmp(key, "--help")) {
            usage(stdout, argv[0]);
            return 0;
        }
        if (!strcmp(key, "--list-sizes")) {
            list_sizes(stdout, "\n");
            return 0;
        }
        if (++i >= argc) {
            fprintf(stderr, "Missing value for %s.\n", key);
            goto invalid;
        }
        if (!strcmp(key, "--size")) {
            size_t j = 0;
            while (j < sizeof sizes / sizeof sizes[0] && strcmp(argv[i], sizes[j])) ++j;
            if (j == sizeof sizes / sizeof sizes[0]) {
                fprintf(stderr, "Invalid --size '%s'. Choose one of: ", argv[i]);
                list_sizes(stderr, ", ");
                return 2;
            }
            size = sizes[j];
        } else if (!strcmp(key, "--example")) {
            example = argv[i];
        } else if (!strcmp(key, "--page")) {
            page = argv[i];
        } else if (!strcmp(key, "--snapshot")) {
            file = argv[i];
        } else goto invalid;
    }

    /* Existing --page buttons|selection|levels commands still open the gallery. */
    static const char *const gallery[] = { "buttons", "selection", "levels" };
    unsigned index = 0;
    bool showcase = example && !strcmp(example, "showcase");
    if (example && !showcase && strcmp(example, "settings")) goto invalid;
    if (page) {
        size_t count = sizeof gallery / sizeof gallery[0];
        while (index < count && strcmp(page, gallery[index])) ++index;
        if (index < count) {
            if (example && !showcase) goto invalid;
            showcase = true;
        } else {
            if (showcase) goto invalid;
            index = 0;
            while (index < SETTINGS_PAGE_COUNT && strcmp(page, settings_page_name(index))) ++index;
            if (index == SETTINGS_PAGE_COUNT) goto invalid;
        }
    }

    int width, height;
    sscanf(size, "%dx%d", &width, &height); /* Only parse a known preset. */
    SDL_SetMainReady();
    if (file) SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    lv_init();
    lv_display_t *display = lv_sdl_window_create(width, height);
    if (!display) {
        fprintf(stderr, "Cannot create display: %s\n", SDL_GetError());
        return 1;
    }
    lv_sdl_window_set_resizeable(display, false);
    lv_sdl_window_set_title(display, showcase ? "PicoUI - Showcase" : "PicoUI - Settings");
    if (!sim_pointer_create()) return 1;
    if (showcase) showcase_create(lv_screen_active(), index);
    else if (!settings_create(lv_screen_active(), index)) {
        lv_deinit();
        return 1;
    }
    if (file) {
        int status = snapshot(display, file);
        lv_deinit();
        return status;
    }
    while (lv_display_get_default()) {
        uint32_t wait = lv_timer_handler();
        SDL_Delay(wait < 10 ? wait : 10);
    }
    lv_deinit();
    return 0;

invalid:
    usage(stderr, argv[0]);
    return 2;
}
