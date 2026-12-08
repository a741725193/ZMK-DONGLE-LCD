# FIELD theme PoC

This branch is the first step of porting the 13 display themes from
`S7venYoung/zmk-prospector` (`display-themes/`) into ZMK-DONGLE-LCD.

The goal is not to replace the Prospector hardware module yet. It keeps:

- `tokyo2006/prospector-zmk-module` ST7789 driver, rotation, backlight
- `dongle-lcd` shield, eyelash_nano pin mapping, split central setup
- the existing RGB battery indicator
- the existing compile-time status-screen selection

and replaces **only** `zmk_display_status_screen()` with the FIELD renderer.
The PoC source is compiled into the app and defines a strong
`zmk_display_status_screen()`; the Prospector module's own
`custom_status_screen.o` is then not pulled from its static library.

## Files

| File | Purpose |
| --- | --- |
| `src/field_poc.c` | Strong status-screen replacement + ZMK event state adapter |
| `src/themes/field/field_layout.c` | FIELD renderer, ported from `display-themes/src/field_layout.c` |
| `src/themes/field/field_layout.h` | Renderer API |
| `src/themes/field/fonts_carrefinho.h` | Local declarations for the four fonts/symbols used by FIELD |
| `CMakeLists.txt` | Builds the PoC only when `CONFIG_ZMK_DONGLE_LCD_FIELD_POC=y` |
| `Kconfig` | New `ZMK_DONGLE_LCD_FIELD_POC` option |
| `build.yaml` | Adds a `dongle-lcd-field-poc` CI target |

The original `custom_status_screen.c` and its operator/field/classic/radii
widgets still compile, and the shield links its screen object as well. The PoC
links with `-Wl,--allow-multiple-definition`; because the app object is first,
its `zmk_display_status_screen()` wins. This avoids relying on `--wrap`, which
did not redirect the call in the CI Zephyr link.

For a long-term merge, replace this link flag by patching/for a fork of the
Prospector module's `custom_status_screen.c` so only one definition exists.

## Build

GitHub Actions: run `Build` and download the `dongle-lcd-field-poc` artifact.

Local build (conceptual; requires a normal ZMK west workspace):

```sh
west build -b eyelash_nano \
  -- -DSHIELD="prospector_adapter dongle-lcd" \
     -DCONFIG_ZMK_STUDIO=y \
     -DCONFIG_ZMK_STUDIO_LOCKING=n \
     -DCONFIG_ZMK_DONGLE_LCD_FIELD_POC=y \
     -DCONFIG_ZMK_WPM=y \
     -DCMAKE_EXE_LINKER_FLAGS=-Wl,--allow-multiple-definition
```

The module must be in `west.yml` as usual, together with
`prospector-zmk-module` and `zmk-module-runtime-input-processor`.

## State mapping

| FIELD input | Source |
| --- | --- |
| layer name/index | `zmk_keymap_highest_layer_active()` + `zmk_keymap_layer_name()` |
| modifiers | `zmk_hid_get_explicit_mods()`; FIELD masks are 0x88 GUI, 0x44 ALT, 0x11 CTRL, 0x22 SHIFT |
| batteries | `zmk_peripheral_battery_state_changed` source 0 → left, source 1 → right |
| connection | `zmk_split_central_status_changed` slot 0/1 |
| USB | `zmk_usb_is_powered()` |
| BLE profile | `zmk_ble_active_profile_index()` / profile connected/open APIs |
| WPM | `zmk_wpm_get_state()` when `CONFIG_ZMK_WPM=y` |

Split battery/peripheral indices are **pairing order**, not guaranteed physical
left/right. `left_hand_slot` / `right_hand_slot` do not exist in this PoC yet;
swap the mapping in `field_poc.c` if the halves are reversed.

## Known limitations

- One theme only. No `display_theme`, no palette selector, no runtime switching.
- No DYA `dongle_display_settings`; the compile-time layout choice remains.
- The status screen is assumed to be 280×240. This matches the Prospector
  adapter's rotated panel and the existing status screens.
- The FIELD idle animation runs even when WPM is 0. If WPM stays 0 on the
  central, check that your core enables `CONFIG_ZMK_WPM` and that split keycode
  events reach the central.
- The first PoC build used `--wrap`; it built and flashed but the stock screen
  remained visible. The current revision defines the status screen directly in
  the app instead; verify this on hardware before porting more themes.
- Flash/RAM must be measured. The PoC adds one renderer and no large assets;
  the later TAPE/BLUEPRINT/TERMINAL/KUROCAT themes are the resource risk.

## Next steps

1. Build the PoC and confirm the panel, rotation, backlight and FIELD layout.
2. Fix battery side mapping and verify split connect/disconnect behavior.
3. Decide between:
   - keeping this adapter architecture and porting themes one by one, or
   - replacing the Prospector layout manager with a runtime theme manager
     (the full 13-theme route).
4. Add a `prospector_layout_manager`-style layer only after the single-theme
   path is proven on hardware. Add DYA `display_theme` / `display_palette`
   afterwards.
