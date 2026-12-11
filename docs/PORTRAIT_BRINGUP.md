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

Centre text (step 3): `LAYER` and the current keymap layer name
(`BASE` by default), plus `240 x 280` at the bottom.

Step 3 reads the layer name once at takeover and then polls the active layer
from one 1-second LVGL timer. The label is only written when the layer index
changes. It still does not use an event listener or a formatting library.

If the image is upside down, add:

```sh
-DCONFIG_ZMK_DONGLE_LCD_PORTRAIT_MINIMAL_180=y
```

If the colours are correct but the image is sheared/garbled, the orientation
was applied after LVGL created its display. Check that the symbol override is
being linked and that `--allow-multiple-definition` is present.

## Why this screen is state-free

Earlier bring-up showed that the panel and LVGL can draw static objects
reliably, while live ZMK state updates were the unstable part. This step keeps
the following out of the equation:

- no `zmk_*` state readers;
- no `lv_label_set_text_fmt()` / `snprintf()` in the display thread;
- no custom/generated fonts (only `lv_font_montserrat_20`);
- no repeated text updates;
- no replacement of `zmk_display_status_screen()`.

It also leaves the Prospector screen in place and only hides its children, so
module-side widget initialisation still happens.

## Progress

| Step | Content | Status |
| --- | --- | --- |
| 1 | Native 240x280 orientation + four-corner static pattern | done |
| 2 | Current keymap layer name, read once at takeover | done |
| 3 | Layer label updated by a 1 s LVGL timer (no events) | done |
| 4 | WPM | next |
| 5 | Left/right battery, one at a time | |
| 6 | USB/BLE output and modifiers | |

Keep the first live update slow (1-2 s), and do not use
`lv_label_set_text_fmt()` or `snprintf()` on this target.
