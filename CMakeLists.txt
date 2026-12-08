# ZMK-DONGLE-LCD
#
# The dongle's battery/connection RGB indicator is built into this module
# (src/battery_rgb.c). Do not add tokyo2006/zmk-battery-rgb as well: both
# would define CONFIG_ZMK_BATTERY_RGB.

zephyr_library()

if(CONFIG_ZMK_BATTERY_RGB)
  zephyr_library_sources(src/battery_rgb.c)
endif()

# FIELD theme proof of concept.
#
# Keep the Prospector hardware module's panel/backlight/state code and replace
# only the status-screen entry point with a linker wrap. The original
# operator/field/classic/radii status_screen.c remains linked but is unused.
if(CONFIG_ZMK_DONGLE_LCD_FIELD_POC)
  zephyr_library_sources(
    src/field_poc.c
    src/themes/field/field_layout.c
  )
  zephyr_include_directories(src/themes/field)

  # zephyr_ld_options() from a module is not applied to the final
  # zephyr_final link in the CI build. Require the wrap to arrive through
  # CMAKE_EXE_LINKER_FLAGS (build.yaml does this for the PoC target).
  if(NOT CMAKE_EXE_LINKER_FLAGS MATCHES "--wrap=zmk_display_status_screen")
    message(WARNING
      "ZMK_DONGLE_LCD_FIELD_POC needs "
      "-DCMAKE_EXE_LINKER_FLAGS=-Wl,--wrap=zmk_display_status_screen; "
      "otherwise the stock status screen stays visible.")
  endif()
endif()
