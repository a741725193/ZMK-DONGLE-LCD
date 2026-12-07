# ZMK-DONGLE-LCD
#
# The dongle's battery/connection RGB indicator is built into this module
# (src/battery_rgb.c). Do not add tokyo2006/zmk-battery-rgb as well: both
# would define CONFIG_ZMK_BATTERY_RGB.

if(CONFIG_ZMK_BATTERY_RGB)
  zephyr_library()
  zephyr_library_sources(src/battery_rgb.c)
endif()
