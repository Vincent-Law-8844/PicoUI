#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include "lvgl.h"
#include "showcase.h"
#include "pointer.h"

static void usage(const char *name)
{
    fprintf(stderr, "Usage: %s [--size WIDTHxHEIGHT] [--page buttons|selection|levels] "
            "[--snapshot FILE.bmp]\nDefault: 320x480, buttons. Each dimension: 240..1024.\n", name);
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
    int width = 320, height = 480;
    unsigned page = 0;
    const char *file = NULL;
    for (int i = 1; i < argc; i++) {
        const char *key = argv[i];
        if (!strcmp(key, "--help")) {
            usage(argv[0]);
            return 0;
        }
        if (++i >= argc) goto invalid;
        if (!strcmp(key, "--size")) {
            char extra;
            if (sscanf(argv[i], "%4dx%4d%c", &width, &height, &extra) != 2 ||
                width < 240 || height < 240 || width > 1024 || height > 1024) goto invalid;
        } else if (!strcmp(key, "--page")) {
            if (!strcmp(argv[i], "buttons")) page = 0;
            else if (!strcmp(argv[i], "selection")) page = 1;
            else if (!strcmp(argv[i], "levels")) page = 2;
            else goto invalid;
        } else if (!strcmp(key, "--snapshot")) {
            file = argv[i];
        } else goto invalid;
    }

    SDL_SetMainReady();
    if (file) SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    lv_init();
    lv_display_t *display = lv_sdl_window_create(width, height);
    if (!display) {
        fprintf(stderr, "Cannot create display: %s\n", SDL_GetError());
        return 1;
    }
    lv_sdl_window_set_resizeable(display, false);
    lv_sdl_window_set_title(display, "PicoUI");
    if (!sim_pointer_create()) return 1;
    showcase_create(lv_screen_active(), page);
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
    usage(argv[0]);
    return 2;
}
