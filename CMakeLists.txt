# ZMK-DONGLE-LCD
#
# The dongle's battery/connection RGB indicator is built into this module
# (src/battery_rgb.c). Do not add tokyo2006/zmk-battery-rgb as well: both
# would define CONFIG_ZMK_BATTERY_RGB.
#
# The portrait display stack (ST7789 driver, LVGL UI, fonts, backlight) is
# compiled by boards/shields/dongle-lcd/CMakeLists.txt when the dongle-lcd
# shield is used.

# The module's own sources need the ZMK app headers (zmk/ble.h, zmk/display.h)
# as well as this module's include/ directory.
zephyr_include_directories(${APPLICATION_SOURCE_DIR}/include)
zephyr_include_directories(include)

zephyr_library()

if(CONFIG_ZMK_BATTERY_RGB)
  zephyr_library_sources(src/battery_rgb.c)
endif()

# Blank the panel and switch the backlight off after inactivity, then wake on
# split key, trackball / touchpad and encoder activity.
if(CONFIG_ZMK_DONGLE_LCD_DISPLAY_IDLE)
  zephyr_library_sources(src/display_idle.c)
endif()

# Vendored ST7789 driver. The override uses zephyr_library_amend(), which is
# only available from a Zephyr module CMakeLists (not from the shield CMake),
# so add the driver subdirectory here and gate it on the dongle shield.
if(CONFIG_SHIELD_DONGLE_LCD AND CONFIG_ZMK_DISPLAY)
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/drivers/display)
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
