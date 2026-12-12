# ZMK-DONGLE-LCD - portrait Operator UI
#
# Compiled only when the dongle-lcd shield is used with the custom status
# screen. The receiver/display nodes themselves live in dongle_lcd.dtsi, so
# the keyboard repository does not need to provide any display hardware.
#
# This CMakeLists runs with the shield directory as the current source dir,
# so resolve the module root explicitly.

get_filename_component(ZMK_DONGLE_LCD_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)

if(CONFIG_ZMK_DISPLAY AND CONFIG_ZMK_DISPLAY_STATUS_SCREEN_CUSTOM)

  zephyr_library()

  # Vendored ST7789 driver: overrides Zephyr's in-tree display_st7789v.c so the
  # panel's init sequence and RGB565 format are used.
  add_subdirectory(${ZMK_DONGLE_LCD_ROOT}/drivers/display
                   ${CMAKE_CURRENT_BINARY_DIR}/display)

  zephyr_library_sources(${ZEPHYR_BASE}/misc/empty_file.c)

  zephyr_library_include_directories(${ZEPHYR_LVGL_MODULE_DIR})
  zephyr_library_include_directories(${ZEPHYR_BASE}/lib/gui/lvgl/)
  zephyr_library_include_directories(${ZEPHYR_BASE}/drivers)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_include_directories(${ZMK_DONGLE_LCD_ROOT}/include)
  zephyr_library_include_directories(
    ${ZMK_DONGLE_LCD_ROOT}/src/ui/operator_portrait
  )

  # custom_status_screen.c includes status_screen.c; do not compile it twice.
  file(GLOB UI_SOURCES ${ZMK_DONGLE_LCD_ROOT}/src/ui/operator_portrait/*.c)
  list(FILTER UI_SOURCES EXCLUDE REGEX "status_screen\\.c$")

  file(GLOB FONT_SOURCES ${ZMK_DONGLE_LCD_ROOT}/src/ui/fonts/*.c)

  zephyr_library_sources(
    ${ZMK_DONGLE_LCD_ROOT}/src/display/custom_status_screen.c
    ${ZMK_DONGLE_LCD_ROOT}/src/display/brightness.c
    ${ZMK_DONGLE_LCD_ROOT}/src/display/orientation.c
    ${ZMK_DONGLE_LCD_ROOT}/src/ui/modifier_order.c
    ${ZMK_DONGLE_LCD_ROOT}/src/events/split_central_status_changed.c
    ${ZMK_DONGLE_LCD_ROOT}/src/split/bluetooth/central_status_changed_observer.c
    ${UI_SOURCES}
    ${FONT_SOURCES}
  )

endif()
