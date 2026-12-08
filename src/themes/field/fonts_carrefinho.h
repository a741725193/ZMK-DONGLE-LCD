/*
 * Local font/symbol shim for the FIELD PoC.
 *
 * The Prospector hardware module compiles all Carrefinho fonts regardless of
 * the selected compile-time layout, so these symbols are available at link
 * time. This header declares only what FIELD uses; including the external
 * module's fonts.h would also work but would tie this file to its conditional
 * CONFIG_PROSPECTOR_STATUS_SCREEN_* declarations.
 */
#pragma once

#include <lvgl.h>

LV_FONT_DECLARE(FR_Regular_36);
LV_FONT_DECLARE(FR_Regular_30);
LV_FONT_DECLARE(FG_Medium_26);
LV_FONT_DECLARE(Symbols_Semibold_32);

/* Material Symbols codepoints used by the FIELD modifier column. */
#define SYMBOL_COMMAND "\xF4\x80\x86\x94"
#define SYMBOL_OPTION  "\xF4\x80\x86\x95"
#define SYMBOL_CONTROL "\xF4\x80\x86\x8D"
#define SYMBOL_SHIFT   "\xF4\x80\x86\x9D"
