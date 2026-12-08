/*
 * Font declarations for the safe INDUSTRIAL-lite renderer.
 *
 * These are exactly the fonts used by the stock OPERATOR status screen and
 * therefore already proven to render on this target. The Prospector hardware
 * module compiles all of its font C files regardless of the selected layout.
 */
#pragma once

#include <lvgl.h>

LV_FONT_DECLARE(DINishExpanded_Light_36);
LV_FONT_DECLARE(FR_Medium_32);
LV_FONT_DECLARE(FG_Medium_26);
LV_FONT_DECLARE(FG_Medium_20);
