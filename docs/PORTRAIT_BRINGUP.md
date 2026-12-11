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

Centre text: `PORTRAIT` / `240 x 280`.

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

## Next steps

1. Add one static value (for example the layer name) once, at takeover time.
2. Add a single LVGL timer that updates only that one label every 1-2 s.
3. Add WPM, then battery, one field at a time.
4. Only after each step is stable, add more layout/objects.

Keep the first live update slow (1-2 s), and do not use
`lv_label_set_text_fmt()` or `snprintf()` on this target.
