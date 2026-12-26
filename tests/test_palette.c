#include "picoui/picoui.h"
#include <math.h>
#include <stdio.h>

typedef struct { int r, g, b; } rgb_t;

/* Drop low bits as on an RGB565 display, then expand to the full sRGB range. */
static rgb_t rgb565(uint32_t hex)
{
    return (rgb_t){ ((hex >> 19) & 31) * 255 / 31,
                    ((hex >> 10) & 63) * 255 / 63,
                    ((hex >> 3) & 31) * 255 / 31 };
}

static double linear(int channel)
{
    double c = channel / 255.0;
    return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4);
}

static double luminance(uint32_t hex)
{
    rgb_t c = rgb565(hex);
    return 0.2126 * linear(c.r) + 0.7152 * linear(c.g) + 0.0722 * linear(c.b);
}

static double contrast(uint32_t fg, uint32_t bg)
{
    double a = luminance(fg) + 0.05, b = luminance(bg) + 0.05;
    return a > b ? a / b : b / a;
}

static bool neutral(uint32_t hex)
{
    rgb_t c = rgb565(hex);
    /* Allow subtle tint and quantization, up to one eighth of the channel range. */
    return LV_MAX(c.r, LV_MAX(c.g, c.b)) - LV_MIN(c.r, LV_MIN(c.g, c.b)) <= 32;
}

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "Seed #%06x (%s): %s failed\n", (unsigned)seed, dark ? "dark" : "light", #expr); \
    return 1; \
} } while (0)

int main(void)
{
    const uint32_t seeds[] = {
        PICO_THEME_DEFAULT_SEED, 0x000000, 0xffffff, 0x808080, 0x807f81,
        0xff0000, 0x00ff00, 0x0000ff, 0xffff00, 0xff00ff, 0x00ffff,
        0x4b237b, 0xff9766, 0x1d8884
    };

    for (int dark = 0; dark <= 1; ++dark) {
        pico_palette_t ref = pico_theme_make(PICO_THEME_DEFAULT_SEED, dark);
        for (size_t i = 0; i < sizeof(seeds) / sizeof(seeds[0]); ++i) {
            uint32_t seed = seeds[i];
            pico_palette_t p = pico_theme_make(seed, dark);
            CHECK(neutral(p.surface) && neutral(p.panel));
            CHECK((luminance(p.text) > luminance(p.panel)) == dark);
            CHECK(contrast(p.text, p.surface) >= 4.5);
            CHECK(contrast(p.text, p.panel) >= 4.5);
            CHECK(contrast(p.on_primary, p.primary) >= 4.5);
            CHECK(contrast(p.on_tonal, p.tonal) >= 4.5);
            CHECK(contrast(p.muted, p.panel) >= 4.5);
            CHECK(contrast(p.muted, p.surface) >= 4.5);
            CHECK(contrast(p.primary, p.panel) >= 4.5);
            CHECK(contrast(p.primary, p.surface) >= 4.5);
            CHECK(contrast(p.success, p.panel) >= 4.5);
            CHECK(contrast(p.info, p.panel) >= 4.5);
            CHECK(contrast(p.warning, p.panel) >= 4.5);
            CHECK(contrast(p.error, p.panel) >= 4.5);
            CHECK(p.success == ref.success && p.info == ref.info);
            CHECK(p.warning == ref.warning && p.error == ref.error);

            rgb_t ok = rgb565(p.success), info = rgb565(p.info);
            rgb_t warn = rgb565(p.warning), error = rgb565(p.error);
            CHECK(ok.g > ok.r && ok.g > ok.b);
            CHECK(info.b > info.g && info.b > info.r);
            CHECK(warn.r > warn.g && warn.g > warn.b);
            CHECK(error.r > error.g && error.r > error.b);
            if (seed == 0xff0000 || seed == 0x0000ff) {
                rgb_t primary = rgb565(p.primary);
                CHECK(seed == 0xff0000 ? primary.r > primary.b : primary.b > primary.r);
            }
        }
    }
    return 0;
}
