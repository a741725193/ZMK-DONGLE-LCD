# Portrait bring-up

This is step 1 of the 240x280 portrait UI: prove the orientation and a clean
boot with no live data.

## Build

In this module's CI, use the `dongle-lcd-portrait-minimal` artifact. Locally:

```sh
west build -b eyelash_nano \
  -- -DSHIELD="prospector_adapter dongle-lcd" \
     -DCONFIG_ZMK_STUDIO=y \
     -DCONFIG_ZMK_STUDIO_LOCKING=n \
     -DCONFIG_ZMK_DONGLE_LCD_PORTRAIT_MINIMAL=y \
     -DCMAKE_EXE_LINKER_FLAGS=-Wl,--allow-multiple-definition
```

`--allow-multiple-definition` is required because this module provides its own
`disp_set_orientation()` and the prospector_adapter module defines the same
symbol. The app object must be the one linked.

## Expected result

| Position | Colour |
| --- | --- |
| top-left | red |
| top-right | green |
| bottom-left | blue |
| bottom-right | yellow |

Current layout (step 6):

```text
SOFLE                          [USB]   (header, output badge right)
LAYER
BASE
WPM
0
BATTERY
85%
90%
[WIN] [ALT] [CTRL] [SHFT]              (modifier keycaps)
```

Battery rows show only the percentage, or `--` when no value is available.
There is no L/R label because ZMK's split source index is pairing order, not a
physical side. One 1-second LVGL timer polls the layer, WPM, endpoint and
modifier state, and reads the cached peripheral battery values. Labels/styles
are only written when their value changes. Split battery events only update a
small cache; they never touch LVGL. Still no `lv_label_set_text_fmt()` /
`snprintf()` in the display thread.

If the image is upside down, add:

```sh
-DCONFIG_ZMK_DONGLE_LCD_PORTRAIT_MINIMAL_180=y
```

If the colours are correct but the image is sheared/garbled, the orientation
was applied after LVGL created its display. Check that the symbol override is
being linked and that `--allow-multiple-definition` is present.

## Design rules

Earlier bring-up showed that the panel and LVGL can draw static objects
reliably, while live ZMK state updates were the unstable part. The current
screen therefore keeps these rules:

- no `lv_label_set_text_fmt()` / `snprintf()` in the display thread;
- no custom/generated fonts (only `lv_font_montserrat_20`);
- only write a label/style when its value actually changes;
- ZMK event callbacks only cache values; LVGL is touched only from the timer;
- no replacement of `zmk_display_status_screen()`.

It also leaves the Prospector screen in place and only hides its children, so
module-side widget initialisation still happens.

## Progress

| Step | Content | Status |
| --- | --- | --- |
| 1 | Native 240x280 orientation + four-corner static pattern | done |
| 2 | Current keymap layer name, read once at takeover | done |
| 3 | Layer label updated by a 1 s LVGL timer (no events) | done |
| 4 | WPM, split battery cache, USB/BLE output | done |
| 5 | Battery percentage only, no L/R labels | done |
| 6 | Modifier keycaps + compact header/output badge | done |

Keep the first live update slow (1-2 s), and do not use
`lv_label_set_text_fmt()` or `snprintf()` on this target.
