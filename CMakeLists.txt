# ZMK-DONGLE-LCD
#
# The dongle's battery/connection RGB indicator is built into this module
# (src/battery_rgb.c). Do not add tokyo2006/zmk-battery-rgb as well: both
# would define CONFIG_ZMK_BATTERY_RGB.

zephyr_library()
target_include_directories(app PRIVATE src)

# HUD link source is always compiled; when CONFIG_ZMK_HUD_LINK is off the file
# provides a tiny no-op getter so style 6 still links.
zephyr_library_sources(src/hud_link.c)

if(CONFIG_ZMK_BATTERY_RGB)
  zephyr_library_sources(src/battery_rgb.c)
endif()

# INDUSTRIAL status-screen theme.
#
# Keeps the Prospector hardware module's panel/backlight/state code and
# replaces only the status-screen component. The renderer is compiled into the
# app so its strong zmk_display_status_screen() can override the module's
# screen object at link time.
if(CONFIG_ZMK_DONGLE_LCD_INDUSTRIAL_THEME OR CONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME)
  target_sources(app PRIVATE src/industrial_theme.c)
  target_include_directories(app PRIVATE
    src/themes
    src/themes/industrial
  )
endif()

if(CONFIG_ZMK_DONGLE_LCD_INDUSTRIAL_THEME)
  target_sources(app PRIVATE src/themes/industrial/industrial_lite.c)
endif()

if(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME)
  target_sources(app PRIVATE
    src/portrait/portrait_ui.c
    src/portrait/portrait_orientation.c
  )
  target_include_directories(app PRIVATE src/portrait)
endif()
