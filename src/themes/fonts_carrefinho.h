/*
 * Shared declarations for Carrefinho fonts/symbols used by the ported themes.
 *
 * The Prospector hardware module compiles all of its font C files regardless
 * of the selected layout, so these symbols are available at link time.
 */
#pragma once

#include <lvgl.h>

/* FIELD */
LV_FONT_DECLARE(FR_Regular_36);
LV_FONT_DECLARE(FR_Regular_30);
LV_FONT_DECLARE(FG_Medium_26);

/* INDUSTRIAL-lite: fonts already used by the stock OPERATOR screen */
LV_FONT_DECLARE(DINishExpanded_Light_36);
LV_FONT_DECLARE(FR_Medium_32);
LV_FONT_DECLARE(FG_Medium_20);

/* FIELD / INDUSTRIAL modifier icons */
LV_FONT_DECLARE(Symbols_Semibold_32);

/* Material Symbols codepoints used by the modifier columns. */
#define SYMBOL_COMMAND "\xF4\x80\x86\x94"
#define SYMBOL_OPTION  "\xF4\x80\x86\x95"
#define SYMBOL_CONTROL "\xF4\x80\x86\x8D"
#define SYMBOL_SHIFT   "\xF4\x80\x86\x9D"
