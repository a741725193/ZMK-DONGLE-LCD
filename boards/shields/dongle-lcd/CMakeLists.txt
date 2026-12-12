# ZMK-DONGLE-LCD - portrait Operator UI
#
# Compiled only when the dongle-lcd shield is used with the custom status
# screen. The receiver/display nodes themselves live in dongle_lcd.dtsi, so
# the keyboard repository does not need to provide any display hardware.

if(CONFIG_ZMK_DISPLAY AND CONFIG_ZMK_DISPLAY_STATUS_SCREEN_CUSTOM)

  zephyr_library()

  # Vendored ST7789 driver: overrides Zephyr's in-tree display_st7789v.c so the
  # panel's init sequence and RGB565 format are used.
  add_subdirectory(${ZEPHYR_CURRENT_MODULE_DIR}/drivers/display)

  zephyr_library_sources(${ZEPHYR_BASE}/misc/empty_file.c)

  zephyr_library_include_directories(${ZEPHYR_LVGL_MODULE_DIR})
  zephyr_library_include_directories(${ZEPHYR_BASE}/lib/gui/lvgl/)
  zephyr_library_include_directories(${ZEPHYR_BASE}/drivers)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_include_directories(${ZEPHYR_CURRENT_MODULE_DIR}/include)
  zephyr_library_include_directories(
    ${ZEPHYR_CURRENT_MODULE_DIR}/src/ui/operator_portrait
  )

  # custom_status_screen.c includes status_screen.c; do not compile it twice.
  file(GLOB UI_SOURCES ${ZEPHYR_CURRENT_MODULE_DIR}/src/ui/operator_portrait/*.c)
  list(FILTER UI_SOURCES EXCLUDE REGEX "status_screen\\.c$")

  file(GLOB FONT_SOURCES ${ZEPHYR_CURRENT_MODULE_DIR}/src/ui/fonts/*.c)

  zephyr_library_sources(
    ${ZEPHYR_CURRENT_MODULE_DIR}/src/display/custom_status_screen.c
    ${ZEPHYR_CURRENT_MODULE_DIR}/src/display/brightness.c
    ${ZEPHYR_CURRENT_MODULE_DIR}/src/display/orientation.c
    ${ZEPHYR_CURRENT_MODULE_DIR}/src/ui/modifier_order.c
    ${UI_SOURCES}
    ${FONT_SOURCES}
  )

endif()
