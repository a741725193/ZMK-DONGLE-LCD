# INDUSTRIAL status-screen theme

Adds a yellow/black INDUSTRIAL dashboard to ZMK-DONGLE-LCD while keeping the
Prospector hardware layer intact.

## What it changes

- Keeps `tokyo2006/prospector-zmk-module` ST7789 driver, rotation, backlight,
  eyelash_nano pin mapping and split central setup.
- Keeps the stock RGB battery indicator.
- Replaces only `zmk_display_status_screen()` with a strong definition compiled
  into the app (`src/industrial_theme.c`).
- Uses only fonts and LVGL widgets already used by the stock OPERATOR screen:
  `DINishExpanded_Light_36`, `FR_Medium_32`, `FG_Medium_26`, `FG_Medium_20`.

## Files

| File | Purpose |
| --- | --- |
| `src/industrial_theme.c` | Screen replacement + ZMK state adapter + first-refresh timer |
| `src/themes/industrial/industrial_lite.c` | Safe INDUSTRIAL renderer |
| `src/themes/industrial/industrial_lite.h` | Renderer API |
| `src/themes/fonts_carrefinho.h` | Local declarations for the four proven fonts |
| `CMakeLists.txt` | Builds the theme when `CONFIG_ZMK_DONGLE_LCD_INDUSTRIAL_THEME=y` |
| `Kconfig` | New theme option |
| `build.yaml` | Adds the `dongle-lcd-industrial` CI target |

## Bezel symmetry

The physical frame is 41.13 mm wide with a 32.63 mm active area; the panel is
left of centre. To make the visible bezels symmetric the theme reserves
`CONFIG_ZMK_DONGLE_LCD_LEFT_MASK_PX` (default **24 px**, about 2.8 mm) of pure
black at the left edge. The content is re-laid out to the remaining width:

```
active width = 280 - 24 = 256 px
height = 240 px unchanged
```

The right edge stays fixed. Changing the mask value shifts/resizes the content
area; re-check the header, battery cards, WPM and footer if you change it.

`CONFIG_ZMK_DONGLE_LCD_LEFT_CORNER_R` (default **60 px**) adds black corner
masks over the left top/bottom of the glass. The physical glass is R5 mm
(about 43 px); 60 px makes the left visible corner rounder while staying below
the simulated outer-frame left radius. The masks are two small A8 canvases
(no full framebuffer).

## Display composition

- Gold 280x55 header with two robot eyes, the keyboard brand from
  `CONFIG_ZMK_KEYBOARD_NAME`, and a USB/BLE/OFF badge
- Gold/ink caution strip
- Large layer name (`BASE` / `LOWER` / `RAISE`)
- WPM number and unit
- Two paper battery cards with eight segments each
- Footer keycaps: CMD / OPT / CTRL / SHIFT

The reference's ultra-heavy industrial font and slanted triangle stripes are
approximated with the proven fonts and straight gold tabs. The generated
industrial fonts and `lv_draw_triangle` artwork were removed after they crashed
this target at first draw.

## Calibration grid

Enable `CONFIG_ZMK_DONGLE_LCD_CALIBRATION_GRID=y` (or build the
`dongle-lcd-calibration` target) to replace the theme with a full 280x240
diagnostic grid:

- centre/origin at the physical active-area centre **(140,120)**;
- 10 px spacing, 1 px lines, white centre cross and dot;
- mirrored line pairs share a hue, so equal distances from the centre can be
  checked by colour; every pair has a different colour;
- the left mask and R60 corner masks are **not** applied, because this is a
  whole-panel measurement screen.

The firmware is static (no WPM/battery state), so it is suitable for a photo.
After measuring, reflash the normal `dongle-lcd-industrial` artifact.

## State mapping

| Display input | Source |
| --- | --- |
| layer | `zmk_keymap_highest_layer_active()` + `zmk_keymap_layer_name()` |
| modifiers | `zmk_hid_get_explicit_mods()`; masks 0x88 GUI, 0x44 ALT, 0x11 CTRL, 0x22 SHIFT |
| batteries | `zmk_peripheral_battery_state_changed` source 0/1 |
| connection | `zmk_split_central_status_changed` slot 0/1 |
| USB | `zmk_usb_is_powered()` |
| BLE | `zmk_ble_active_profile_index()` / profile connected API |
| WPM | `zmk_wpm_get_state()` when `CONFIG_ZMK_WPM=y` |

Split peripheral indices are pairing order, not guaranteed physical left/right.

The first live read is deferred by 300 ms in an LVGL timer. Until then the
screen shows the renderer's defaults (`BASE`, `0 WPM`, `--`). Immediate reads
from `zmk_display_status_screen()` were intentionally removed during bring-up;
the timer keeps startup safe while still updating without a keypress.

## Build

GitHub Actions: run `Build` and download the `dongle-lcd-industrial` artifact.
The normal `dongle-lcd-eyelash_nano` artifact remains the rollback firmware.

Local build:

```sh
west build -b eyelash_nano \
  -- -DSHIELD="prospector_adapter dongle-lcd" \
     -DCONFIG_ZMK_STUDIO=y \
     -DCONFIG_ZMK_STUDIO_LOCKING=n \
     -DCONFIG_ZMK_DONGLE_LCD_INDUSTRIAL_THEME=y \
     -DCONFIG_ZMK_WPM=y \
     -DCMAKE_EXE_LINKER_FLAGS=-Wl,--allow-multiple-definition
```

## Known limitations

- The Prospector module still compiles its own status-screen object; the build
  uses `-Wl,--allow-multiple-definition` and the app definition wins. A future
  clean-up should patch/fork `custom_status_screen.c` so only one definition
  exists.
- One theme only. No DYA `display_theme`, palette selector or runtime switching.
- The header brand follows `CONFIG_ZMK_KEYBOARD_NAME`; if that is empty it
  falls back to `CORNE`. Long names are ellipsized inside the available header
  width.
- Generated industrial fonts, Symbols modifier glyphs and triangle caution
  stripes are not used. Reintroducing them requires testing each font/draw call
  on the target; the earlier versions crashed at first draw.
- Flash/RAM: the safe-font build is only a few KB larger than the stock
  firmware. A 49 KB LVGL pool is not required for this renderer.
