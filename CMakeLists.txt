# ZMK-DONGLE-LCD
#
# The dongle's battery/connection RGB indicator is built into this module
# (src/battery_rgb.c). Do not add tokyo2006/zmk-battery-rgb as well: both
# would define CONFIG_ZMK_BATTERY_RGB.
#
# The portrait display stack (ST7789 driver, LVGL UI, fonts, backlight) is
# compiled by boards/shields/dongle-lcd/CMakeLists.txt when the dongle-lcd
# shield is used.

zephyr_library()

if(CONFIG_ZMK_BATTERY_RGB)
  zephyr_library_sources(src/battery_rgb.c)
endif()

# Blank the panel and switch the backlight off after inactivity, then wake on
# split key, trackball / touchpad and encoder activity.
if(CONFIG_ZMK_DONGLE_LCD_DISPLAY_IDLE)
  zephyr_library_sources(src/display_idle.c)
endif()

# ---------------------------------------------------------------------------
# Legacy bring-up screens (kept for reference, not used by the portrait UI).
# ---------------------------------------------------------------------------

# INDUSTRIAL status-screen theme.
if(CONFIG_ZMK_DONGLE_LCD_INDUSTRIAL_THEME)
  target_sources(app PRIVATE
    src/industrial_theme.c
    src/themes/industrial/industrial_lite.c
  )
  target_include_directories(app PRIVATE
    src/themes
    src/themes/industrial
  )
endif()

# Minimal portrait bring-up screen.
if(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_MINIMAL)
  target_sources(app PRIVATE
    src/portrait_minimal/portrait_minimal.c
    src/portrait_minimal/portrait_orientation.c
  )
endif()
