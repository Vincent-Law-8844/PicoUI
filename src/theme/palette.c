#include "picoui/picoui.h"

const pico_palette_t pico_light = {
    .surface = 0xf6f5fd, .panel = 0xffffff, .text = 0x201d35,
    .muted = 0x615e77, .divider = 0xe7e5f0, .primary = 0x5745c2,
    .on_primary = 0xffffff, .tonal = 0xe8e4ff, .on_tonal = 0x382990,
    .outline = 0x797590, .accent = 0x17927e,
    .success = 0x146338, .info = 0x15549d, .warning = 0x8a460b, .error = 0xa52b39,
};

const pico_palette_t pico_dark = {
    .surface = 0x121a1d, .panel = 0x242e31, .text = 0xe3edef,
    .muted = 0xb3c1c4, .divider = 0x354448, .primary = 0x9ed4de,
    .on_primary = 0x00363d, .tonal = 0x294347, .on_tonal = 0xc0e9ee,
    .outline = 0x879499, .accent = 0x57d589,
    .success = 0x57d589, .info = 0x95caff, .warning = 0xffba78, .error = 0xffaaaa,
};

/* Stretch the seed's channel differences to a bounded range at a target
 * luma. A minimum span keeps near-gray seeds from amplifying color noise. */
typedef struct {
    int r, g, b, span, luma;
} hue_t;

static uint32_t tone(hue_t h, int luma, int range)
{
    int base = luma - (h.luma * range + 128) / 256;
    base = LV_CLAMP(0, base, 255 - range);
    int r = base + (h.r * range + h.span / 2) / h.span;
    int g = base + (h.g * range + h.span / 2) / h.span;
    int b = base + (h.b * range + h.span / 2) / h.span;
    return (r << 16) | (g << 8) | b;
}

pico_palette_t pico_theme_make(uint32_t seed_rgb, bool dark)
{
    seed_rgb &= 0xffffffu;
    if (dark && seed_rgb == PICO_THEME_DEFAULT_SEED) return pico_dark;

    int r = seed_rgb >> 16, g = (seed_rgb >> 8) & 255, b = seed_rgb & 255;
    int low = LV_MIN(r, LV_MIN(g, b)), high = LV_MAX(r, LV_MAX(g, b));
    hue_t h = {r - low, g - low, b - low, LV_MAX(high - low, 32), 0};
    h.luma = (54 * h.r + 183 * h.g + 19 * h.b) / h.span;

    /* Keep status colors independent of the user's seed. */
    pico_palette_t p = dark ? pico_dark : pico_light;
    p.surface = dark ? tone(h, 25, 11) : tone(h, 245, 6);
    p.panel = dark ? tone(h, 44, 13) : 0xffffff;
    p.text = dark ? tone(h, 235, 12) : tone(h, 34, 9);
    p.muted = dark ? tone(h, 191, 17) : tone(h, 82, 13);
    p.divider = dark ? tone(h, 65, 19) : tone(h, 219, 10);
    p.outline = dark ? tone(h, 146, 18) : tone(h, 117, 18);
    p.tonal = dark ? tone(h, 62, 30) : tone(h, 231, 23);
    p.on_tonal = dark ? tone(h, 225, 46) : tone(h, 53, 64);
    /* Green and yellow need less chroma to stay dark on light surfaces. */
    p.primary = dark ? tone(h, 201, 72) : tone(h, 77, 140 - h.luma / 5);
    p.on_primary = dark ? tone(h, 38, 44) : 0xffffff;
    p.accent = p.success;
    return p;
}
