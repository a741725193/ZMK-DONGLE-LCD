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
# only the status-screen component. Compiling the strong
# zmk_display_status_screen() definition into the app means the Prospector
# module's custom_status_screen.o is not pulled from its static library.
if(CONFIG_ZMK_DONGLE_LCD_FIELD_POC)
  target_sources(app PRIVATE src/field_poc.c)
  if(NOT CONFIG_ZMK_DONGLE_LCD_POC_MINIMAL)
    target_sources(app PRIVATE src/themes/field/field_layout.c)
  endif()
  target_include_directories(app PRIVATE src/themes/field)
endif()
