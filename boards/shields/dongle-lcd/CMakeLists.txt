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

  zephyr_library_sources(${ZEPHYR_BASE}/misc/empty_file.c)

  zephyr_library_include_directories(${ZEPHYR_LVGL_MODULE_DIR})
  zephyr_library_include_directories(${ZEPHYR_BASE}/lib/gui/lvgl/)
  zephyr_library_include_directories(${ZEPHYR_BASE}/drivers)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_include_directories(${ZMK_DONGLE_LCD_ROOT}/include)

  if(CONFIG_ZMK_DONGLE_LCD_UI_THEME_A)
    set(UI_DIR industrial_a)
    set(UI_SCREEN a_status_screen.c)
  elseif(CONFIG_ZMK_DONGLE_LCD_UI_THEME_V3)
    set(UI_DIR operator_v3)
    set(UI_SCREEN status_screen.c)
  else()
    set(UI_DIR operator_portrait)
    set(UI_SCREEN status_screen.c)
  endif()

  zephyr_library_include_directories(
    ${ZMK_DONGLE_LCD_ROOT}/src/ui/${UI_DIR}
  )

  # custom_status_screen.c includes the selected status screen; do not compile
  # it twice.
  file(GLOB UI_SOURCES ${ZMK_DONGLE_LCD_ROOT}/src/ui/${UI_DIR}/*.c)
  list(REMOVE_ITEM UI_SOURCES ${ZMK_DONGLE_LCD_ROOT}/src/ui/${UI_DIR}/${UI_SCREEN})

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
