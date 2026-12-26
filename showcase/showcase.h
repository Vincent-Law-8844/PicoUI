#pragma once

#include "lvgl.h"

/* One gallery per simulator. Build once on an empty screen, page index is zero-based. */
enum { SHOWCASE_PAGE_COUNT = 3 };
void showcase_create(lv_obj_t *screen, unsigned initial_page);
unsigned showcase_page(void);
