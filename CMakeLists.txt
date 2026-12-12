# ZMK-DONGLE-LCD
#
# The dongle's battery/connection RGB indicator is built into this module
# (src/battery_rgb.c). Do not add tokyo2006/zmk-battery-rgb as well: both
# would define CONFIG_ZMK_BATTERY_RGB.

zephyr_library()

if(CONFIG_ZMK_BATTERY_RGB)
  zephyr_library_sources(src/battery_rgb.c)
endif()

# INDUSTRIAL status-screen theme.
#
# Keeps the Prospector hardware module's panel/backlight/state code and
# replaces only the status-screen component. The renderer is compiled into the
# app so its strong zmk_display_status_screen() can override the module's
# screen object at link time.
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

# Minimal portrait bring-up screen. This is deliberately separate from the
# industrial theme: it overrides disp_set_orientation() and takes over the
# active LVGL screen from a timer, without replacing the module's status-screen
# function or creating any live widgets.
if(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_MINIMAL)
  target_sources(app PRIVATE
    src/portrait_minimal/portrait_minimal.c
    src/portrait_minimal/portrait_orientation.c
  )
endif()

# Orientation-only override for the single-tree Prospector portrait layout.
if(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_ORIENTATION)
  target_sources(app PRIVATE
    src/portrait_minimal/portrait_orientation.c
  )
endif()

# Blank the panel and switch the backlight off after inactivity, then wake on
# split key, trackball / touchpad and encoder activity.
if(CONFIG_ZMK_DONGLE_LCD_DISPLAY_IDLE)
  target_sources(app PRIVATE
    src/display_idle.c
  )
endif()
