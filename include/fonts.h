#pragma once

#include <lvgl.h>

/*
 * Fonts used by the portrait Operator screen.
 *
 * Only these six are vendored so the module does not pull in the stock
 * Prospector theme fonts. The symbol fonts are intentionally not included:
 * the caps badge draws its lock with basic LVGL objects.
 */
LV_FONT_DECLARE(FG_Medium_20);
LV_FONT_DECLARE(FG_Medium_21);
LV_FONT_DECLARE(FG_Medium_26);
LV_FONT_DECLARE(DINishExpanded_Light_36);
LV_FONT_DECLARE(FR_Medium_32);
LV_FONT_DECLARE(DINish_Medium_24);
